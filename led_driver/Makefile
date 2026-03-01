KDIR := /lib/modules/$(shell uname -r)/build
PWD  := $(shell pwd)

obj-m := led_driver.o

all: led_driver test_app

led_driver:
	$(MAKE) -C $(KDIR) M=$(PWD) modules

test_app: test_app.c
	$(CC) -o test_app test_app.c

clean:
	$(MAKE) -C $(KDIR) M=$(PWD) clean
	rm -f test_app
