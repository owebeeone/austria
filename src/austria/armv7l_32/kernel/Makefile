obj-m += enable-ccr.o

VERS=$(shell uname -r)
#VERS=4.14.79-v7+

all:
	make -C /lib/modules/$(VERS)/build M=$(PWD) modules
 
clean:
	make -C /lib/modules/$(VERS)/build M=$(PWD) clean
