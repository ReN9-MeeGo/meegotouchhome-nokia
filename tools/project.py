"""Per-project settings shared by the tools."""
BINARY = "target/call-ui"      # the original, stripped
# .text outside these bounds is crt code (crt1/crti/crtbegin before, libc_nonshared
# __libc_csu_* and crtend after) and goes into no unit.
UNITS_START = 0x2d794
UNITS_END = 0xe7d64
# moc units (one per header); the mgen model/style units and rtcomtp follow them
MOC_START = 0xcad0c
MOC_END = 0xd9d04
