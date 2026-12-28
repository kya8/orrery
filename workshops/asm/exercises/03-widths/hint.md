## 03 · Hints

1. A 32-bit destination write does two jobs here. It copies the record
   and clears the high half of RAX.
2. Pair registers of the same width. EDI supplies 32 bits, SIL supplies
   eight. Write the smaller part last.
3. Use `mov eax, edi` followed by `mov al, sil`. Check the two different
   destination widths with `./orrery asm lint 03`.
