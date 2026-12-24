"""Per-project settings shared by the tools."""
BINARY = "target/meegotouchhome"      # the original: stripped, prelinked ET_EXEC
# .text outside these bounds is crt code (crt1/crti/crtbegin before, libc_nonshared after)
# and goes into no unit. Order: sources, mgen model and style data, moc.
UNITS_START = 0x25444
GEN_START = 0x7ef88
MOC_START = 0x92960
UNITS_END = 0x9ba1c
