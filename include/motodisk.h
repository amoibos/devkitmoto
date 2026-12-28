/*-------------------------------------------------------------------------
   motodisk.h - read floppy disks of Thomson MO and TO computers

   Copyright (C) 2026, devkitMOTO contributors

   This library is free software; you can redistribute it and/or modify it
   under the terms of the GNU General Public License as published by the
   Free Software Foundation; either version 2, or (at your option) any
   later version.

   This library is distributed in the hope that it will be useful,
   but WITHOUT ANY WARRANTY; without even the implied warranty of
   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
   GNU General Public License for more details.

   You should have received a copy of the GNU General Public License
   along with this library; see the file COPYING. If not, write to the
   Free Software Foundation, 51 Franklin Street, Fifth Floor, Boston,
   MA 02110-1301, USA.

   As a special exception, if you link this library with other files,
   some of which are compiled with SDCC, to produce an executable,
   this library does not by itself cause the resulting executable to
   be covered by the GNU General Public License. This exception does
   not however invalidate any other reasons why the executable file
   might be covered by the GNU General Public License.
-------------------------------------------------------------------------*/

#ifndef __MOTODISK_H
#define __MOTODISK_H 1

/* Errors. Other values are the status of the disk controller. */
#define MOTO_DISK_OK         0
#define MOTO_DISK_DAMAGED    0xfd /* the directory or FAT is not valid */
#define MOTO_DISK_NOT_FOUND  0xfe
#define MOTO_DISK_NONE       0xff /* no disk controller */

/* Read a sector of 256 bytes. drive: 0 to 3, each side of a disk is a drive.
   track: 0 to 79, sector: 1 to 16. Returns MOTO_DISK_OK or an error. */
unsigned char moto_disk_sector (unsigned char drive, unsigned char track, unsigned char sector, void *buffer);

/* Files on disks with the format of BASIC and 256 bytes per sector. Only one
   file can be open. It does not have to be closed. */
extern unsigned char moto_disk_drive; /* used by moto_open, default: 0 */
extern unsigned char moto_disk_error; /* result of the last function below */

/* name: e.g. "PICTURE.DAT". Returns MOTO_DISK_OK or an error. */
unsigned char moto_open (const char *name);
/* Returns the number of bytes, less than count at the end of the file or
   after an error. Fastest if count is large. */
unsigned int moto_read (void *buffer, unsigned int count);
/* Open and read a file of up to size bytes. Returns the number of bytes, 0 after an error. */
unsigned int moto_load (const char *name, void *buffer, unsigned int size);

#endif
