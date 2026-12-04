/* glibc 2.11.2 applies DT_RELCOUNT to each eager relocation range.
 * Keep the PLT relocations contiguous with the ordinary range so it is
 * processed once. This affects link-time section layout only. */
SECTIONS {
  .rel.plt : { *(.rel.plt) *(.rel.iplt) }
} INSERT AFTER .rel.dyn;
