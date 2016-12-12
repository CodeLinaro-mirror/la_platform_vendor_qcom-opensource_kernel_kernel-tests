
===============================================================================
Ktime test Documentation
===============================================================================

TEST:	Create a simple kthread for each cpu and add a timer event in each kthread,
	compare the timer wakeup time with requested interval and update error count.

Usage: ./ktime_test.sh [-n | --nominal] [-r | --repeatability] [-s | --stress]
			[-c | --custom <interval> <grace>]
		-n | --nominal:
			interval: 10
			grace period: 2
			time per test: 10sec
		-s | --stress:
			interval: 30
			grace period: 1
			time per test: 30sec
		-r | --repeatability
			interval: 60
			grace period: 1
			time per test: 60sec
		-v | --verbosity
			prints debug information
		-c | --custom:
			interval: <interval>
			grace period: <grace>
			time per test: interval (sec).

	interval : Next timer event will be added by interval no of jiffies.
	grace	 : Event expiry grace period in jiffies.
Example:
	./ktime_test.sh -n -v
	./ktime_test.sh -c 20 1 -v


Target support: all

