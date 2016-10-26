/*
 * Copyright (c) 2016, The Linux Foundation. All rights reserved.
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 and
 * only version 2 as published by the Free Software Foundation.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 */

/*
 * Main intention is track the jiffies latency
 * track timer expiry in all online cores, notify latency.
 */

#include <linux/module.h>
#include <linux/errno.h>
#include <linux/smp.h>
#include <linux/cpu.h>
#include <linux/cpumask.h>
#include <linux/kthread.h>
#include <linux/ktime.h>
#include <linux/atomic.h>
#include <linux/hrtimer.h>
#include <linux/delay.h>
#include <linux/debugfs.h>

struct ktimer {
	struct task_struct *ts;
	struct timer_list timer;
	struct hrtimer hrtimer;
	ktime_t last;
	ktime_t hr_last;
};

struct ktimer kt[NR_CPUS];
static int repeat;
atomic_t err_cnt;

/* No. of Jiffies for next event */
static int interval = 10;
module_param(interval, uint, 0644);
MODULE_PARM_DESC(interval, "Time interval between each event\n"
		 "\tAdd an event to each timer after interval of time.");

static int grace = 1;
module_param(grace, uint, 0644);
MODULE_PARM_DESC(grace, "Grace period for events to consider as errors\n"
		 "\tIf event triggered after grace period, increment error count.");

static void ttimer_handle(unsigned long data)
{
	int diff, cpu = smp_processor_id();
	unsigned long req_j = kt[cpu].timer.expires;
	unsigned long crnt_j = jiffies;
	ktime_t prev_t = kt[cpu].last;
	ktime_t crnt_t = ktime_get();


	diff = ktime_to_ms(crnt_t) - ktime_to_ms(prev_t);
	if ((diff - ((interval - grace) * 10)) < 0) {
		pr_err("ktime test: CPU:%d Woke up early %d msec expected: %d msec\n",
			cpu, diff, interval * 10);
		atomic_inc(&err_cnt);
	} else if (diff > ((interval + grace) * 10)) {
		pr_err("ktime test: CPU:%d Wokeup after %d msec expected: %d msec\n",
			cpu, diff, interval * 10);
		atomic_inc(&err_cnt);
	}

	if ((crnt_j - req_j) > grace)
		pr_err("ktime test: CPU:%d jiffies: current: %ld prev: %ld\n",
			cpu, crnt_j, req_j);

	/* Restart timer */
	if (repeat) {
		kt[cpu].timer.expires = jiffies + interval;
		kt[cpu].last = ktime_get();
		add_timer_on(&kt[cpu].timer, smp_processor_id());
	}
}

static enum hrtimer_restart hrtimer_handle(struct hrtimer *t)
{
	int cpu = smp_processor_id();
	ktime_t prev_t = kt[cpu].hr_last;
	ktime_t crnt_t = ktime_get();
	unsigned int diff;

	diff = (ktime_to_ms(crnt_t) - ktime_to_ms(prev_t));
	if ((diff - (interval * 10)) < 0) {
		pr_err("ktime test: CPU:%d Woke up early %d msec expected: %d msec\n",
			cpu, diff, interval * 10);
		atomic_inc(&err_cnt);
	} else if (diff > ((interval + grace) * 10)) {
		pr_err("ktime test: CPU:%d Wokeup after %d msec expected: %d msec\n",
			cpu, diff, interval * 10);
		atomic_inc(&err_cnt);
	}
	kt[cpu].hr_last = ktime_get();
	hrtimer_forward(t, t->base->get_time(), ms_to_ktime(interval * 10));

	return HRTIMER_RESTART;
}

static int tthread_func(void *arg)
{
	int cpu = smp_processor_id();

	init_timer(&kt[cpu].timer);
	kt[cpu].timer.function = ttimer_handle;
	kt[cpu].timer.expires = jiffies + interval;
	kt[cpu].last = ktime_get();
	add_timer_on(&kt[cpu].timer, cpu);
	pr_debug("Added timer on %d\n", cpu);

	hrtimer_init(&kt[cpu].hrtimer, CLOCK_MONOTONIC, HRTIMER_MODE_PINNED);
	kt[cpu].hrtimer.function = hrtimer_handle;
	kt[cpu].hr_last = ktime_get();
	hrtimer_start(&kt[cpu].hrtimer, ms_to_ktime(interval * 10),
			HRTIMER_MODE_ABS_PINNED);
	pr_debug("Added Hrtimer on %d\n", cpu);

	do {
		msleep(interval * 10);
	} while (!kthread_should_stop());

	repeat = 0;
	hrtimer_cancel(&kt[cpu].hrtimer);
	del_timer_sync(&kt[cpu].timer);
	return 0;
}

static void stop_ktimetest(void)
{
	int cpu;

	for_each_online_cpu(cpu)
		kthread_stop(kt[cpu].ts);
}

static int set_ktimetest(void *data, u64 val)
{
	int cpu;
	char thrdname[20] = "";

	if (val > 0) {
		get_online_cpus();
		for_each_online_cpu(cpu) {
			snprintf(thrdname, sizeof(thrdname),
				 "ktimetest%d", cpu);
			kt[cpu].ts = kthread_create(&tthread_func,
						 NULL, thrdname);
			if (IS_ERR(kt[cpu].ts)) {
				pr_err("Unable to create the kthread\n");
				return  PTR_ERR(kt[cpu].ts);
			}
			kthread_bind(kt[cpu].ts, cpu);
			wake_up_process(kt[cpu].ts);
		}
		repeat = 1;
		put_online_cpus();
	} else {
		stop_ktimetest();
		repeat = 0;
	}

	return 0;
}

static int get_ktimetest(void *data, u64 *val)
{
	*val = atomic_read(&err_cnt);
	return 0;
}

DEFINE_SIMPLE_ATTRIBUTE(ktimetest_fops, get_ktimetest, set_ktimetest, "%llu\n");

static struct dentry *ktest_d, *ktest_f;

static int __init ktimetest_init(void)
{
	ktest_d = debugfs_create_dir("ktimetest", 0);
	if (!ktest_d) {
		pr_err("Failed to create the debugfs dir\n");
		return -ENODEV;
	}

	ktest_f = debugfs_create_file("start", 0644, ktest_d, NULL,
			&ktimetest_fops);
	if (!ktest_f) {
		pr_err("ktimer-test: Unable to create debug entry\n");
		return -ENODEV;
	}

	return 0;
}

static void __exit ktimetest_exit(void)
{
	debugfs_remove_recursive(ktest_d);
}
module_init(ktimetest_init);
module_exit(ktimetest_exit);

MODULE_LICENSE("GPL v2");
MODULE_DESCRIPTION("MSM ktime test");
