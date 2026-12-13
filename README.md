# iEvolution Bootstrap

This is a build of an customized version of HBMenu with DS Firwmare style graphics/sounds setup to autoboot boot.nds. Based on HBMenu Deluxe but simplified for use on iEvolution.

It will try to autoboot nrioUSB.nds if a N-Card USB cart is inserted if on DS Lite. Holding B or any other button down while booting can skip this behavior and bring up filebrower UI. Filebrowser will come up by default if none of the autoboot files can be found.

Holding B brings up the file menu instead of autobooting.
Holding X on boot if on DS Lite will boot to GBA mode. If a compatible gbaframe.bmp is found in root directory, CycloDS folder, or GBA_SIGN folder it will be loaded for GBA mode.
Holding any other button will kipp booting nrioUSB.nds if a USB cart is present in slot2 on a DS/DS Lite. (not applicable for DSi/3DS)

Currently the main package is prepared as arm7.bin, arm9.bin, twl9.bin, and header.bin. Use CycloDSFlash_Tool to inject them into a ievodump file and then flash the resulting file.
Optionally you may flash the provided banner files to customize the banners the internal roms your cart uses. banner.bin will replace Cooking Coach banner, and banner_ntr.bin will replace Mech Assault banner.

Note if you wish to still use iEvolution's menu you will need to provide a decrypted copy of it in NDS format and use it as your boot.nds file if you wish to autoboot to it.


# License
Note: While the GPL license allows you to distribute modified versions of this program it would be appreciated if any improvements are contributed to devkitPro. Ultimately the community as a whole is better served by having a single official source for tools, applications and libraries.

The latest sources may be obtained from devkitPro git using the command: `git clone git@github.com:devkitPro/nds-hb-menu.git`

```
 Copyright (C) 2005 - 2017
	Michael "Chishm" Chisholm
	Dave "WinterMute" Murphy

 This program is free software; you can redistribute it and/or
 modify it under the terms of the GNU General Public License
 as published by the Free Software Foundation; either version 2
 of the License, or (at your option) any later version.

 This program is distributed in the hope that it will be useful,
 but WITHOUT ANY WARRANTY; without even the implied warranty of
 MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 GNU General Public License for more details.

 You should have received a copy of the GNU General Public License
 along with this program; if not, write to the Free Software
 Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA  02110-1301, USA.
 ```
