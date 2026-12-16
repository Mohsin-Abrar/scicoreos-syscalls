obj-m += schedinfo.o
KDIR ?= /home/mohsin/SciCoreOS/kernel/linux-6.18.67

all:
	$(MAKE) -C $(KDIR) M=$(PWD) modules

clean:
	$(MAKE) -C $(KDIR) M=$(PWD) clean
