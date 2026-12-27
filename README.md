# TerraMaster.F2-210 U-boot


## Introduction
This a U-boot port for the TerraMaster F2-210, though it should be usable on any RTD1296 board (with a suitable board config file / DTS).
This is not a full port, it relies on the original U-boot to initialise several key components including DRAM controllers.</br>
So, <b>DO NOT OVERWRITE THE ORIGINAL U-BOOT INSTALLATION!!!</b>

The question that then follows is why do it?</br>
The original U-Boot is old, U-Boot 2015.07, and lacking several key features.
One of the missing features is the ability to boot from disk, which for a NAS is pretty poor.
Other features that I wanted include EFI and improved filesystem support.

<b>Boilerplate:</br>
This port has been created from the previously released BananaPi W2 U-boot & Linux source and experimentation only.</br>
I have no access to the RTD129x reference manual, or any additional information on the F2-210.</br>
While this functions on my device, I can not attest to it's suitability on any other system!!!</br>
So, this is supplied entirely in good faith, with absolutely no warranty given or implied, so you use it at your own risk!!!</b>


## Supported features
| Feature		 | Implemented		 | Notes 							 |
| ---------------------- | --------------------- | ------------------------------------------------------------- |
| Board config  	 | In progress		 |								 |
| Watchdog		 | Done			 | Supports power off & reset					 |
| Reset controller	 | Done			 | 								 |
| Clock controller	 | Partial		 | Only implemented CGC						 |
| GPIO controller	 | Done			 | 								 |
| SATA controller	 | Partial		 | Only supports one port					 |
| SATA PHY		 | Done			 | 								 |
| RTC			 | Done			 | 								 |
| RNG			 | Done			 | 								 |
| SPI flash		 | Done			 | 								 |
| U-boot environment	 | Done			 | 								 |
| USB			 | Partial		 | Requires original U-boot to initialise ports first (1)	 |
| Network		 | Partial		 | Requires original U-boot to initialise port first (2)	 |
| Secondary CPUs	 | spin-table		 | Implemented generic 'spin-table' CPU release (3)		 |
| PSCI			 | Basic		 | Implmented PSCI interface for shutdown/reset (4)		 |
| EFI			 | In Progress		 | EFI is generally working (5)	 |

1. USB currently requires 'usb start' to be run in the original U-boot for the interfaces to be accessible.
2. Very little code was implemented (comparatively), so believe that this is relying on the original U-boot to work.
3. The Realtek kernel relies on their own 'spin-table' implementation which is incompatible with standard kernels. Implemented generic 'spin-table' as a replacement (N.B. this is SoC revision dependent, and only tested on my system).
4. Added EL3 PSCI interface (for the Linux kernel) with the basic power controls, reset & shutdown.
5. Currently EFI passes built-in selftests, can load an EFI kernel, and GRUB can boot kernels. Looking to implement SecureBoot.


## Build
This has been built on a Debian ARM64 system, but should cross-compile okay.
To build:
```
make clean
make rtd1296_tmf2-210_defconfig
make -j 6
```


## Testing
Before installing on the system it is worth testing whether it actually functions.
I have been using the 'screen' application to interact with the device.
To transfer you'll also need the 'sx' utility, which is part of the lrzsz package.
To start screen:
```
screen <path_2_tty_device> 115200
```
Then power on the device, and keep hitting 'Escape' until it drops you to a prompt: 
```
Realtek>
```
Then:
```
loady 0x02000000
```
Once you see '## Ready for binary (ymodem) download to 0x02000000 at 115200 bps...', press 'Ctrl+a' and then ':'.
This will open screen's command window, enter:
```
exec !! /usr/bin/sx --ymodem -b <path_2_uboot_src_dir>/u-boot.bin
```
This will slowly upload the binary that was built, resulting eventually with something like:
```
Realtek> loady 0x02000000
## Ready for binary (ymodem) download to 0x02000000 at 115200 bps...
CSending: u-boot.bin
Ymodem sectors/kbytes sent:   0/ 0kRetry 0: NAK on sector
Retry 0: NAK on sector
Bytes Sent:1392512   BPS:10086
Sending:
Ymodem sectors/kbytes sent:   0/ 0k
Transfer complete
xyzModem - CRC mode, 10881(SOH)/0(STX)/0(CAN) packets, 5 retries
## Total Size      = 0x00153f70 = 1392496 Bytes
Realtek>
```
Then run:
```
go 0x02000000
```
Which should start the newly built U-boot, resulting in a prompt: 
```
Celliwig>
```
At which point you can test out the functionality of the U-boot binary.


## Installation
These instructions are only relavent to the TM F2-210, and in particular the firmware revision that shipped with my device.
You will need to work out the memory map of the SPI ROM.
This can be done in a number of different ways, including noting where the original firmware loads data from.
You can also easily dump the SPI ROM using the new U-Boot binary, and use various tools like 'binwalk' to examine it.
In the firmware that shipped with my device there is a kernel image at 0x00260000, and an initrd at 0x009e0000.
I decided that as I was completely replacing the firmware, these could be removed.
You first need to erase the SPI flash, using the command:
```
rtkspi erase 0x00260000 0x800000
```
Then download and write the new firmware using (in the old U-Boot):
```
loady 0x02000000
rtkspi write 0x00260000 0x02000000 <u-boot.bin_size>
```
This should result in the new U-boot binary being written to the flash ROM.
To make this bootable, the 'bootcmd' environment variable needs to be updated, so:
```
setenv uboot_addr 0x02000000
setenv uboot_boot 'usb start; rtkspi read 0x00260000 ${uboot_addr} 0x800000; go ${uboot_addr}'
setenv bootcmd 'run uboot_boot'
saveenv
```
Resetting the device should then result in booting the new U-boot (chainload by the previous version).

