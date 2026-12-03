MODULE_NAME := timer_mod
KDIR := /lib/modules/$(shell uname -r)/build
PWD := $(shell pwd)

obj-m := $(MODULE_NAME).o

.PHONY: all clean load unload format check

all:
	$(MAKE) -C $(KDIR) M=$(PWD) modules

clean:
	$(MAKE) -C $(KDIR) M=$(PWD) clean

load: all
	sudo insmod $(MODULE_NAME).ko

unload:
	sudo rmmod $(MODULE_NAME) || true

format:
	clang-format -i -style=file $(MODULE_NAME).c

check:
	@if [ -f $(CHECKPATCH) ]; then \
		$(CHECKPATCH) --no-tree -f $(MODULE_NAME).c; \
	else \
		echo "WARNING: checkpatch.pl not found at $(CHECKPATCH)"; \
	fi
	
	@echo ""
	@grep -q "MODULE_LICENSE" $(MODULE_NAME).c && \
		echo "✓ MODULE_LICENSE found" || \
		(echo "✗ ERROR: MODULE_LICENSE not found"; exit 1)
	
	@grep -q "module_init" $(MODULE_NAME).c && \
		echo "✓ module_init found" || \
		(echo "✗ ERROR: module_init not found"; exit 1)
	
	@grep -q "module_exit" $(MODULE_NAME).c && \
		echo "✓ module_exit found" || \
		(echo "✗ ERROR: module_exit not found"; exit 1)
	
	@echo ""
	@$(MAKE) -C $(KDIR) M=$(PWD) clean >/dev/null 2>&1
	@$(MAKE) -C $(KDIR) M=$(PWD) modules 2>&1 | \
		grep -i "warning\|error" && \
		(echo "✗ WARNING: compilation warnings found"; exit 1) || \
		echo "✓ No compilation warnings"
	@echo "Все проверки пройдены"
