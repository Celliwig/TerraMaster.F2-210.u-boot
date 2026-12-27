# TerraMaster.F2-210 U-boot


## Introduction
This a U-boot port for the TerraMaster F2-210, though it should be usable on any RTD1296 board (with a suitable board config file).
This is not a full port, it relies on the original U-boot to initialise several key components including DRAM controllers.
So, <b>DO NOT OVERWRITE THE ORIGINAL U-BOOT INSTALLATION!!!</b>
The question that then follows is why do it?
The original U-Boot is old, U-Boot 2015.07, and lacking several key features.
One of the missing features is the ability to boot from disk, which for a NAS is pretty poor.
Other features that I wanted include EFI and improved filesystem support.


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
| EFI			 | In progress		 | EFI passes selftest, but fails to load GRUB proper (5)	 |

1. USB currently requires 'usb start' to be run in the original U-boot for the interfaces to be accessible.
2. Very little code was implemented (comparatively), so believe that this is relying on the original U-boot to work.
3. The Realtek kernel relies on their own 'spin-table' implementation which is incompatible with standard kernels. Implemented generic 'spin-table' as a replacement.
4. Added EL3 PSCI interface (for the Linux kernel) with the basic power controls, reset & shutdown.
5. Currently EFI passes built-in selftests, can load an EFI kernel, and even GRUB with no modules linked in. Faults when presented with a normal GRUB build however.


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
Then power on the device, and keep hitting 'Escape' until it drops you to a prompt: Realtek>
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
Which should start the newly built U-boot, resulting in a prompt: Celliwig>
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

N.B. I found it useful to sanity check what I was doing by using the 'md5sum' and 'sha1sum' commands in the new U-Boot to make sure that when I was erasing/writing flash, I was not destroying important data, i.e. the original U-boot.
U-Boot is running out of RAM, so it will continue to function if you accidently overwrite something in ROM, but you do need to replace it before resetting the device.
This can be done using:
```
md5sum 0x88100000 0x00260000
sha1sum 0x88100000 0x00260000
```

## Debugging
It is useful when developing low level code to be able to easily reset a device if it's not functioning correctly, especially if you don't have the device next to you.
Thankfully the RTD1296 has a built-in watchdog timer (SoCs generally do), but it is not enabled/exposed by the old U-boot firmware.
This doesn't stop you from using it however, you just need to program it directly.
To enable the watchdog manually for debugging purposes (the device will reset after the given timeout):

### To enable the watchdog (5 seconds, 27000x1000x5=0x80BEFC0)
```
mw.l 0x98007680 0x000000A5
mw.l 0x98007684 0x00000001
mw.l 0x9800768C 0x080BEFC0
mw.l 0x98007680 0x000000FF
```

### To enable the watchdog (20 seconds, 27000x1000x20=0x202FBF00)
```
mw.l 0x98007680 0x000000A5
mw.l 0x98007684 0x00000001
mw.l 0x9800768C 0x202FBF00
mw.l 0x98007680 0x000000FF
```

### To enable the watchdog (120 seconds, 27000x1000x120=0xC11E7A00)
```
mw.l 0x98007680 0x000000A5
mw.l 0x98007684 0x00000001
mw.l 0x9800768C 0xC11E7A00
mw.l 0x98007680 0x000000FF
```
