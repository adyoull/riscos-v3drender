/* v3d_draw_prog.h: made by tools/qpu/mkscale (Mesa's QPU packer),
   V3D 4.2. PRESENT's scaling as a draw (0.40): the coordinate,
   vertex and fragment shaders, described in tools/qpu/mkscale.c. */
static const uint64_t v3d_draw_cs[] = {
  0x3de02181bc807000ull,	/* ldvpmv_in rf1, 0              ; nop */
  0x3de02182bc807001ull,	/* ldvpmv_in rf2, 1              ; nop */
  0x3de010c6bbfc0028ull,	/* nop                           ; mov rf3, 0x3f800000 */
  0x3de01106bbfc0000ull,	/* nop                           ; mov rf4, 0 */
  0x3de02180f8837100ull,	/* stvpmv 0, rf4                 ; nop */
  0x3de02180f8837101ull,	/* stvpmv 1, rf4                 ; nop */
  0x3de02180f8837102ull,	/* stvpmv 2, rf4                 ; nop */
  0x3de02180f88370c3ull,	/* stvpmv 3, rf3                 ; nop */
  0x3de02180f8837044ull,	/* stvpmv 4, rf1                 ; nop */
  0x3de02180f8837085ull,	/* stvpmv 5, rf2                 ; nop */
  0x3c003186bb816000ull,	/* vpmwt -                       ; nop */
  0x3c203186bb800000ull,	/* nop                           ; nop                         ; thrsw */
  0x3c003186bb800000ull,	/* nop                           ; nop */
  0x3c003186bb800000ull,	/* nop                           ; nop */
};
static const uint64_t v3d_draw_vs[] = {
  0x3de02181bc807000ull,	/* ldvpmv_in rf1, 0              ; nop */
  0x3de02182bc807001ull,	/* ldvpmv_in rf2, 1              ; nop */
  0x3de02185bc807002ull,	/* ldvpmv_in rf5, 2              ; nop */
  0x3de02186bc807003ull,	/* ldvpmv_in rf6, 3              ; nop */
  0x3de010c6bbfc0028ull,	/* nop                           ; mov rf3, 0x3f800000 */
  0x3de01106bbfc0000ull,	/* nop                           ; mov rf4, 0 */
  0x3de02180f8837040ull,	/* stvpmv 0, rf1                 ; nop */
  0x3de02180f8837081ull,	/* stvpmv 1, rf2                 ; nop */
  0x3de02180f8837102ull,	/* stvpmv 2, rf4                 ; nop */
  0x3de02180f88370c3ull,	/* stvpmv 3, rf3                 ; nop */
  0x3de02180f8837144ull,	/* stvpmv 4, rf5                 ; nop */
  0x3de02180f8837185ull,	/* stvpmv 5, rf6                 ; nop */
  0x3c003186bb816000ull,	/* vpmwt -                       ; nop */
  0x3c203186bb800000ull,	/* nop                           ; nop                         ; thrsw */
  0x3c003186bb800000ull,	/* nop                           ; nop */
  0x3c003186bb800000ull,	/* nop                           ; nop */
};
static const uint64_t v3d_draw_fs[] = {
  0x3d00f186bb800000ull,	/* nop                           ; nop                         ; ldvary.rf3 */
  0x3c003186bb800000ull,	/* nop                           ; nop */
  0x54000105b6fad0c0ull,	/* or rf5, r5, r5                ; fmul rf4, rf3, rf0 */
  0x3d01a1870583e105ull,	/* fadd rf7, rf4, rf5            ; nop                         ; ldvary.rf6 */
  0x3c003186bb800000ull,	/* nop                           ; nop */
  0x54000209b6fad180ull,	/* or rf9, r5, r5                ; fmul rf8, rf6, rf0 */
  0x3c00218a0583e209ull,	/* fadd rf10, rf8, rf9           ; nop */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbf80280ull,	/* nop                           ; mov tmut, rf10 */
  0x3c003846bbf801c0ull,	/* nop                           ; mov tmus, rf7 */
  0x3c203186bb800000ull,	/* nop                           ; nop                         ; thrsw */
  0x3c003186bb800000ull,	/* nop                           ; nop */
  0x3c003186bb800000ull,	/* nop                           ; nop */
  0x3c82f186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf11 */
  0x3c833186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf12 */
  0x3c203186bb800000ull,	/* nop                           ; nop                         ; thrsw */
  0x3c203186bb800000ull,	/* nop                           ; nop                         ; thrsw */
  0x3c003186bb800000ull,	/* nop                           ; nop */
  0x3c0031c6bbf802c0ull,	/* nop                           ; mov tlb, rf11 */
  0x3c0031c6bbf80300ull,	/* nop                           ; mov tlb, rf12 */
  0x3c203186bb800000ull,	/* nop                           ; nop                         ; thrsw */
  0x3c003186bb800000ull,	/* nop                           ; nop */
  0x3c003186bb800000ull,	/* nop                           ; nop */
};
static const uint64_t v3d_draw_fs_const[] = {
  0x3d82f186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf11 */
  0x3d833186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf12 */
  0x3c203186bb800000ull,	/* nop                           ; nop                         ; thrsw */
  0x3c203186bb800000ull,	/* nop                           ; nop                         ; thrsw */
  0x3c003186bb800000ull,	/* nop                           ; nop */
  0x3c0031c6bbf802c0ull,	/* nop                           ; mov tlb, rf11 */
  0x3c0031c6bbf80300ull,	/* nop                           ; mov tlb, rf12 */
  0x3c203186bb800000ull,	/* nop                           ; nop                         ; thrsw */
  0x3c003186bb800000ull,	/* nop                           ; nop */
  0x3c003186bb800000ull,	/* nop                           ; nop */
};
static const uint64_t v3d_draw_cs_mark[] = {
  0x3d853186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf20 */
  0x3d857186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf21 */
  0x3c00318bb6836540ull,	/* or tmud, rf21, rf21           ; nop */
  0x3c003346bbf80500ull,	/* nop                           ; mov tmuau, rf20 */
  0x3c003186bb815000ull,	/* tmuwt -                       ; nop */
  0x3de02181bc807000ull,	/* ldvpmv_in rf1, 0              ; nop */
  0x3de02182bc807001ull,	/* ldvpmv_in rf2, 1              ; nop */
  0x3de010c6bbfc0028ull,	/* nop                           ; mov rf3, 0x3f800000 */
  0x3de01106bbfc0000ull,	/* nop                           ; mov rf4, 0 */
  0x3de02180f8837100ull,	/* stvpmv 0, rf4                 ; nop */
  0x3de02180f8837101ull,	/* stvpmv 1, rf4                 ; nop */
  0x3de02180f8837102ull,	/* stvpmv 2, rf4                 ; nop */
  0x3de02180f88370c3ull,	/* stvpmv 3, rf3                 ; nop */
  0x3de02180f8837044ull,	/* stvpmv 4, rf1                 ; nop */
  0x3de02180f8837085ull,	/* stvpmv 5, rf2                 ; nop */
  0x3c003186bb816000ull,	/* vpmwt -                       ; nop */
  0x3c203186bb800000ull,	/* nop                           ; nop                         ; thrsw */
  0x3c003186bb800000ull,	/* nop                           ; nop */
  0x3c003186bb800000ull,	/* nop                           ; nop */
};
static const uint64_t v3d_draw_vs_mark[] = {
  0x3d853186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf20 */
  0x3d857186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf21 */
  0x3c00318bb6836540ull,	/* or tmud, rf21, rf21           ; nop */
  0x3c003346bbf80500ull,	/* nop                           ; mov tmuau, rf20 */
  0x3c003186bb815000ull,	/* tmuwt -                       ; nop */
  0x3de02181bc807000ull,	/* ldvpmv_in rf1, 0              ; nop */
  0x3de02182bc807001ull,	/* ldvpmv_in rf2, 1              ; nop */
  0x3de02185bc807002ull,	/* ldvpmv_in rf5, 2              ; nop */
  0x3de02186bc807003ull,	/* ldvpmv_in rf6, 3              ; nop */
  0x3de010c6bbfc0028ull,	/* nop                           ; mov rf3, 0x3f800000 */
  0x3de01106bbfc0000ull,	/* nop                           ; mov rf4, 0 */
  0x3de02180f8837040ull,	/* stvpmv 0, rf1                 ; nop */
  0x3de02180f8837081ull,	/* stvpmv 1, rf2                 ; nop */
  0x3de02180f8837102ull,	/* stvpmv 2, rf4                 ; nop */
  0x3de02180f88370c3ull,	/* stvpmv 3, rf3                 ; nop */
  0x3de02180f8837144ull,	/* stvpmv 4, rf5                 ; nop */
  0x3de02180f8837185ull,	/* stvpmv 5, rf6                 ; nop */
  0x3c003186bb816000ull,	/* vpmwt -                       ; nop */
  0x3c203186bb800000ull,	/* nop                           ; nop                         ; thrsw */
  0x3c003186bb800000ull,	/* nop                           ; nop */
  0x3c003186bb800000ull,	/* nop                           ; nop */
};
static const uint64_t v3d_draw_fs_mark[] = {
  0x3d00f186bb800000ull,	/* nop                           ; nop                         ; ldvary.rf3 */
  0x3c003186bb800000ull,	/* nop                           ; nop */
  0x54000105b6fad0c0ull,	/* or rf5, r5, r5                ; fmul rf4, rf3, rf0 */
  0x3d01a1870583e105ull,	/* fadd rf7, rf4, rf5            ; nop                         ; ldvary.rf6 */
  0x3c003186bb800000ull,	/* nop                           ; nop */
  0x54000209b6fad180ull,	/* or rf9, r5, r5                ; fmul rf8, rf6, rf0 */
  0x3c00218a0583e209ull,	/* fadd rf10, rf8, rf9           ; nop */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbf80280ull,	/* nop                           ; mov tmut, rf10 */
  0x3c003846bbf801c0ull,	/* nop                           ; mov tmus, rf7 */
  0x3c203186bb800000ull,	/* nop                           ; nop                         ; thrsw */
  0x3c003186bb800000ull,	/* nop                           ; nop */
  0x3c003186bb800000ull,	/* nop                           ; nop */
  0x3c82f186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf11 */
  0x3c833186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf12 */
  0x3d853186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf20 */
  0x3d857186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf21 */
  0x3c00318bb6836540ull,	/* or tmud, rf21, rf21           ; nop */
  0x3c003346bbf80500ull,	/* nop                           ; mov tmuau, rf20 */
  0x3c003186bb815000ull,	/* tmuwt -                       ; nop */
  0x3c203186bb800000ull,	/* nop                           ; nop                         ; thrsw */
  0x3c203186bb800000ull,	/* nop                           ; nop                         ; thrsw */
  0x3c003186bb800000ull,	/* nop                           ; nop */
  0x3c0031c6bbf802c0ull,	/* nop                           ; mov tlb, rf11 */
  0x3c0031c6bbf80300ull,	/* nop                           ; mov tlb, rf12 */
  0x3c203186bb800000ull,	/* nop                           ; nop                         ; thrsw */
  0x3c003186bb800000ull,	/* nop                           ; nop */
  0x3c003186bb800000ull,	/* nop                           ; nop */
};
static const uint64_t v3d_draw_fs_vary[] = {
  0x3d00f186bb800000ull,	/* nop                           ; nop                         ; ldvary.rf3 */
  0x3c003186bb800000ull,	/* nop                           ; nop */
  0x54000105b6fad0c0ull,	/* or rf5, r5, r5                ; fmul rf4, rf3, rf0 */
  0x3d01a1870583e105ull,	/* fadd rf7, rf4, rf5            ; nop                         ; ldvary.rf6 */
  0x3c003186bb800000ull,	/* nop                           ; nop */
  0x54000209b6fad180ull,	/* or rf9, r5, r5                ; fmul rf8, rf6, rf0 */
  0x3c00218a0583e209ull,	/* fadd rf10, rf8, rf9           ; nop */
  0x3c00218b3583e1caull,	/* vfpack rf11, rf7, rf10        ; nop */
  0x3d833186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf12 */
  0x3c203186bb800000ull,	/* nop                           ; nop                         ; thrsw */
  0x3c203186bb800000ull,	/* nop                           ; nop                         ; thrsw */
  0x3c003186bb800000ull,	/* nop                           ; nop */
  0x3c0031c6bbf802c0ull,	/* nop                           ; mov tlb, rf11 */
  0x3c0031c6bbf80300ull,	/* nop                           ; mov tlb, rf12 */
  0x3c203186bb800000ull,	/* nop                           ; nop                         ; thrsw */
  0x3c003186bb800000ull,	/* nop                           ; nop */
  0x3c003186bb800000ull,	/* nop                           ; nop */
};
