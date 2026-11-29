/* Build check: fail if the program would reach into the book area, because
   loading a book would then overwrite the end of the program.
   Added to the link as an extra linker script, next to the SDK's own.
   0x10000000 is where flash starts; 64K must match BOOK_OFFSET in flash_layout.h. */
ASSERT(__flash_binary_end <= 0x10000000 + 64K,
       "The program no longer fits below the book area: raise BOOK_OFFSET (flash_layout.h, flash_check.ld, convert.py)")
