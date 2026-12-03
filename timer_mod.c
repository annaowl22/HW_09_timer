#define pr_fmt(fmt) KBUILD_MODNAME ": " fmt

#include <linux/init.h>
#include <linux/jiffies.h>
#include <linux/kobject.h>
#include <linux/module.h>
#include <linux/spinlock.h>
#include <linux/string.h>
#include <linux/sysfs.h>
#include <linux/timer.h>

#define DEFAULT_INTERVAL_MS 30000
#define FIVE_MINUTES_MS (5 * 60 * 1000)

static struct timer_list hello_timer;
static unsigned long start_jiffies;
static unsigned int call_counter;

static unsigned int interval_ms = DEFAULT_INTERVAL_MS;
static DEFINE_SPINLOCK(interval_lock);

static struct kobject *timer_kobj;

static ssize_t interval_show(struct kobject *kobj, struct kobj_attribute *attr,
                             char *buf) {
  unsigned int val;
  unsigned long flags;

  spin_lock_irqsave(&interval_lock, flags);
  val = interval_ms;
  spin_unlock_irqrestore(&interval_lock, flags);

  return sprintf(buf, "%u\n", val);
}

static ssize_t interval_store(struct kobject *kobj, struct kobj_attribute *attr,
                              const char *buf, size_t count) {
  unsigned int new_interval;
  unsigned long flags;
  int ret;

  ret = kstrtouint(buf, 10, &new_interval);
  if (ret)
    return ret;

  if (new_interval < 100) {
    pr_warn("interval too small, minimum is 100 ms\n");
    return -EINVAL;
  }

  spin_lock_irqsave(&interval_lock, flags);
  interval_ms = new_interval;
  spin_unlock_irqrestore(&interval_lock, flags);

  pr_info("interval changed to %u ms\n", new_interval);

  if (timer_pending(&hello_timer)) {
    mod_timer(&hello_timer, jiffies + msecs_to_jiffies(new_interval));
  }

  return count;
}

static struct kobj_attribute interval_attr =
    __ATTR(interval_ms, 0644, interval_show, interval_store);

static struct attribute *timer_attrs[] = {
    &interval_attr.attr,
    NULL,
};

static const struct attribute_group timer_attr_group = {
    .attrs = timer_attrs,
};

static void hello_timer_callback(struct timer_list *t) {
  unsigned long elapsed_ms;
  unsigned int minutes;
  unsigned int current_interval;
  unsigned long flags;

  call_counter++;

  elapsed_ms = jiffies_to_msecs(jiffies - start_jiffies);
  minutes = elapsed_ms / (60 * 1000);

  pr_info("min=%u: Hello, timer! (call #%u)\n", minutes, call_counter);

  if (time_before(jiffies, start_jiffies + msecs_to_jiffies(FIVE_MINUTES_MS))) {

    spin_lock_irqsave(&interval_lock, flags);
    current_interval = interval_ms;
    spin_unlock_irqrestore(&interval_lock, flags);

    mod_timer(&hello_timer, jiffies + msecs_to_jiffies(current_interval));
  } else {
    pr_info("5 minutes elapsed, timer stopped\n");
  }
}

static int __init timer_mod_init(void) {
  int ret;

  timer_kobj = kobject_create_and_add("timer_demo", kernel_kobj);
  if (!timer_kobj) {
    pr_err("failed to create kobject\n");
    return -ENOMEM;
  }

  ret = sysfs_create_group(timer_kobj, &timer_attr_group);
  if (ret) {
    pr_err("failed to create sysfs group\n");
    kobject_put(timer_kobj);
    return ret;
  }

  start_jiffies = jiffies;
  call_counter = 0;

  timer_setup(&hello_timer, hello_timer_callback, 0);
  mod_timer(&hello_timer, jiffies + msecs_to_jiffies(interval_ms));

  pr_info("module loaded, interval=%u ms\n", interval_ms);
  return 0;
}

static void __exit timer_mod_exit(void) {
  del_timer_sync(&hello_timer);

  sysfs_remove_group(timer_kobj, &timer_attr_group);
  kobject_put(timer_kobj);

  pr_info("module unloaded\n");
}

module_init(timer_mod_init);
module_exit(timer_mod_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Anna");
MODULE_DESCRIPTION("Timer-based hello module with sysfs-configurable interval");