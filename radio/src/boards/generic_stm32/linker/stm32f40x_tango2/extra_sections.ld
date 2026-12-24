/* Extra sections for the TBS radios (Tango 2, Mambo) — delegates to the generic stm32f40x ones,
 * then adds a safety check that .data never overlaps CrossfireSharedData. */
INCLUDE ../stm32f40x/extra_sections.ld

ASSERT(_sdata >= 0x10000400,
       "TBS: .data overlaps CrossfireSharedData at CCM base (0x10000000-0x100003FF)")
