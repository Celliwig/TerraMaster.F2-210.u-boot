# U-boot debugging


## Screen (terminal emulator)

### Transfer binary using screen
In U-boot:
```
loady 0x00400000
```
In screen, press Ctrl-A + ':', then:
```
#### U-boot bin
exec !! sx --ymodem -b /<...path_2_dir..>/TerraMaster.F2-210.u-boot/u-boot.bin

#### EFI
exec !! sx --ymodem -b /<...path_2_dir..>/TerraMaster.F2-210.u-boot/lib/efi_loader/dbginfodump.efi
exec !! sx --ymodem -b /<...path_2_dir..>/TerraMaster.F2-210.u-boot/lib/efi_loader/dtbdump.efi
exec !! sx --ymodem -b /<...path_2_dir..>/TerraMaster.F2-210.u-boot/lib/efi_loader/helloworld.efi
exec !! sx --ymodem -b /<...path_2_dir..>/TerraMaster.F2-210.u-boot/lib/efi_loader/initrddump.efi
exec !! sx --ymodem -b /<...path_2_dir..>/TerraMaster.F2-210.u-boot/lib/efi_loader/smbiosdump.efi
```


## Hardware

### Dump registers
```
md.l 0x98000000 0x40000
```


## GPIO

### Registers

#### MISC [0x9801b100]
* Direction: 0x00, 0x04, 0x08, 0x0c
* Output: 0x10, 0x14, 0x18, 0x1c
* Input: 0x20, 0x24, 0x28, 0x2c

#### ISO [0x98007100]
* Direction: 0x00, 0x18
* Output: 0x04, 0x1c
* Input: 0x08, 0x20

#### Pins
* LED disk 1:	misc[20]	0x9801b110[20]
* LED disk 2:	misc[17]	0x9801b110[17]
* LED lan:	misc[99]	0x9801b11c[3]
* LED alert:	misc[22]	0x9801b110[22]
* LED speaker:	misc[100]	0x9801b11c[4]
* LED ctrl:	misc[24]	0x9801b110[24]


## Watchdog

### Enable watchdog (using DM device)

To enable the watchdog (60 secs):
```
wdt dev watchdog@0x98007680
wdt start 60000
```

### Enable watchdog (directly manipulating registers)

* To enable the watchdog with delay: 5 secs [27000x1000x5=0x80BEFC0]
```
mw.l 0x98007680 0x000000A5
mw.l 0x98007684 0x00000001
mw.l 0x9800768C 0x080BEFC0
mw.l 0x98007680 0x000000FF
```

* To enable the watchdog with delay: 20 secs [27000x1000x20=0x202FBF00]
```
mw.l 0x98007680 0x000000A5
mw.l 0x98007684 0x00000001
mw.l 0x9800768C 0x202FBF00
mw.l 0x98007680 0x000000FF
```

* To enable the watchdog with delay: 120 seconds [27000x1000x20=0xC11E7A00]
```
mw.l 0x98007680 0x000000A5
mw.l 0x98007684 0x00000001
mw.l 0x9800768C 0xC11E7A00
mw.l 0x98007680 0x000000FF
```
