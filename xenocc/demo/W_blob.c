__asm__(
".section .rdata,\"dr\"\n"
".globl W_blob\n"
"W_blob:\n"
".incbin \"W.xeno\"\n"
".globl W_blob_end\n"
"W_blob_end:\n"
".text\n");
