/*
 * LFDD - Linux Firmware Debug Driver
 * File: libmem.c
 *
 * Copyright (C) 2006 - 2010 Merck Hung <merckhung@gmail.com>
 *
 * This software is licensed under the terms of the GNU General Public
 * License version 2, as published by the Free Software Foundation, and
 * may be copied, distributed, and modified under those terms.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 */
#include <linux/module.h>
#include <linux/init.h>
#include <linux/errno.h>
#include <linux/miscdevice.h>
#include <linux/fcntl.h>
#include <linux/proc_fs.h>

#include <linux/delay.h>

#include <asm/io.h>
#include <asm/irq.h>
#include <asm/uaccess.h>

#include <linux/version.h>
#if LINUX_VERSION_CODE < KERNEL_VERSION(3, 4, 0)
#include <asm/system.h>
#endif

#include <linux/highmem.h>
#include <linux/mm.h>
#include <linux/io.h>
#include <asm/pgtable.h>

#include "lfdd.h"


/*
 * One mapped piece of physical memory, never crossing a page.
 *
 * System RAM is reached through the kernel's direct mapping. Everything else
 * (MMIO, ROM, holes) needs a mapping of its own: being below high_memory does
 * not mean an address is mapped, as the PCI hole sits below the end of RAM on
 * machines with more than about 3GB.
 */
struct lfdd_map {

    void __iomem    *io;    /* ioremap()ed, or NULL             */
    void            *ram;   /* direct mapping / memremap()ed    */
    int             remapped;
};


/*
 * RAM is not always present in the direct mapping, and the pages of the
 * kernel's code are read only there. Touching them anyway is an oops, which
 * restarts systems with panic_on_oops.
 */
static int lfdd_check_ram( void *ram, int write ) {

    unsigned int level;
    pte_t *pte = lookup_address( (unsigned long)ram, &level );

    if( !pte || !(pte_val( *pte ) & _PAGE_PRESENT) ) {

        return -EFAULT;
    }

    return (write && !(pte_val( *pte ) & _PAGE_RW)) ? -EACCES : 0;
}


static int lfdd_map( struct lfdd_map *m, unsigned long long addr, unsigned int len, int write ) {

    memset( m, 0, sizeof( *m ) );

    // Accesses that cross a page are not supported, nor is anything above 4GB
    if( (((addr & (PAGE_SIZE - 1)) + len) > PAGE_SIZE) || (addr > 0xffffffffULL) ) {

        return -EINVAL;
    }

    if( page_is_ram( addr >> PAGE_SHIFT ) ) {

#ifdef CONFIG_HIGHMEM
        if( (addr + len) > virt_to_phys( high_memory ) ) {

            return -EINVAL;
        }
#endif
        m->ram = phys_to_virt( addr );
        return lfdd_check_ram( m->ram, write );
    }

    m->io = ioremap( addr, len );
    if( m->io ) {

        return 0;
    }

#if LINUX_VERSION_CODE >= KERNEL_VERSION(4, 3, 0)
    // Firmware tables may already be mapped write-back by the kernel
    m->ram = memremap( addr, len, MEMREMAP_WB );
    m->remapped = 1;
#endif
    return m->ram ? 0 : -ENOMEM;
}


static void lfdd_unmap( struct lfdd_map *m ) {

    if( m->io ) {

        iounmap( m->io );
    }
#if LINUX_VERSION_CODE >= KERNEL_VERSION(4, 3, 0)
    else if( m->remapped ) {

        memunmap( m->ram );
    }
#endif
}


/* Reads as FF where nothing can be mapped */
static unsigned int lfdd_mem_read( unsigned int addr, int size ) {

    struct lfdd_map m;
    unsigned int value = 0xffffffff >> (32 - size * 8);

    if( lfdd_map( &m, addr, size, 0 ) ) {

        return value;
    }

    switch( size ) {

        case 1:     value = m.io ? readb( m.io ) : *(volatile unsigned char *)m.ram;        break;
        case 2:     value = m.io ? readw( m.io ) : *(volatile unsigned short int *)m.ram;   break;
        default:    value = m.io ? readl( m.io ) : *(volatile unsigned int *)m.ram;         break;
    }

    lfdd_unmap( &m );
    return value;
}


/* Ignored where nothing can be mapped, or where the kernel keeps it read only */
static void lfdd_mem_write( unsigned int value, unsigned int addr, int size ) {

    struct lfdd_map m;

    if( lfdd_map( &m, addr, size, 1 ) ) {

        return;
    }

    switch( size ) {

        case 1:
            if( m.io )  writeb( value, m.io );
            else        *(volatile unsigned char *)m.ram = value;
            break;

        case 2:
            if( m.io )  writew( value, m.io );
            else        *(volatile unsigned short int *)m.ram = value;
            break;

        default:
            if( m.io )  writel( value, m.io );
            else        *(volatile unsigned int *)m.ram = value;
            break;
    }

    lfdd_unmap( &m );
}


unsigned char lfdd_mem_read_byte( unsigned int addr ) {

    return lfdd_mem_read( addr, 1 );
}


unsigned short int lfdd_mem_read_word( unsigned int addr ) {

    return lfdd_mem_read( addr, 2 );
}


unsigned int lfdd_mem_read_dword( unsigned int addr ) {

    return lfdd_mem_read( addr, 4 );
}


void lfdd_mem_write_byte( unsigned int value, unsigned int addr ) {

    lfdd_mem_write( value, addr, 1 );
}


void lfdd_mem_write_word( unsigned int value, unsigned int addr ) {

    lfdd_mem_write( value, addr, 2 );
}


void lfdd_mem_write_dword( unsigned int value, unsigned int addr ) {

    lfdd_mem_write( value, addr, 4 );
}


void lfdd_mem_read_256byte( struct lfdd_mem_t *pmem ) {

    struct lfdd_map m;
    unsigned int done, len, i;
    unsigned long long addr;

    memset( pmem->mass_buf, 0xff, LFDD_MASSBUF_SIZE );

    // At most two pieces, split at the page boundary
    for( done = 0 ; done < LFDD_MASSBUF_SIZE ; done += len ) {

        addr = (unsigned long long)pmem->addr + done;
        len = PAGE_SIZE - (addr & (PAGE_SIZE - 1));
        if( len > (LFDD_MASSBUF_SIZE - done) ) {

            len = LFDD_MASSBUF_SIZE - done;
        }

        if( lfdd_map( &m, addr, len, 0 ) ) {

            continue;
        }

        for( i = 0 ; i < len ; i++ ) {

            pmem->mass_buf[ done + i ] = m.io ? readb( m.io + i ) : *((volatile unsigned char *)m.ram + i);
        }
        lfdd_unmap( &m );
    }
}
