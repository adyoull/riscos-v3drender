/* scale_progs.h: made by tools/qpu/mkscale: PRESENT's scaling program
   (0.38) and parts of it, for V3DJob's timings. */
static const uint64_t scale_full4[] = {
  0x3d807186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf1 */
  0x3d80f186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf3 */
  0x3d813186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf4 */
  0x3d817186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf5 */
  0x3d81b186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf6 */
  0x3d81f186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf7 */
  0x3d823186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf8 */
  0x3d827186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf9 */
  0x3d82b186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf10 */
  0x3d82f186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf11 */
  0x3d833186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf12 */
  0x3d837186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf13 */
  0x3d83b186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf14 */
  0x3d83f186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf15 */
  0x3d843186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf16 */
  0x3d847186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf17 */
  0x3c003186bb800000ull,	/* nop                           ; nop */
  0x3de031807c83e010ull,	/* shl r0, rf0, -16              ; nop */
  0x3de031807d83800cull,	/* shr r0, r0, 12                ; nop */
  0x3c003181bb802000ull,	/* eidx r1                       ; nop */
  0x3c00318038808000ull,	/* add r0, r0, r1                ; nop */
  0x3c00318078830040ull,	/* min r0, r0, rf1               ; nop */
  0x3de031817d83e010ull,	/* shr r1, rf0, -16              ; nop */
  0x3c00148238e06100ull,	/* add r2, rf4, r0               ; mov rf18, r0 */
  0x3c003182fc802000ull,	/* itof r2, r2                   ; nop */
  0x3de031820583a027ull,	/* fadd r2, r2, 0x3f000000       ; nop */
  0x540014c6bbc80180ull,	/* nop                           ; fmul rf19, r2, rf6 */
  0x3c0031807c83e48aull,	/* shl r0, rf18, rf10            ; nop */
  0x3c00219438830200ull,	/* add rf20, r0, rf8             ; nop */
  0x3de021957c839002ull,	/* shl rf21, r1, 2               ; nop */
  0x3de031833883e540ull,	/* add r3, rf21, 0               ; nop */
  0x3c002196788330c0ull,	/* min rf22, r3, rf3             ; nop */
  0x3c0031833883e156ull,	/* add r3, rf5, rf22             ; nop */
  0x3c003183fc803000ull,	/* itof r3, r3                   ; nop */
  0x3de031830583b027ull,	/* fadd r3, r3, 0x3f000000       ; nop */
  0x540030c6bbcc01c0ull,	/* nop                           ; fmul r3, r3, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbec0000ull,	/* nop                           ; mov tmut, r3 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3de031833883e541ull,	/* add r3, rf21, 1               ; nop */
  0x3c002197788330c0ull,	/* min rf23, r3, rf3             ; nop */
  0x3c0031833883e157ull,	/* add r3, rf5, rf23             ; nop */
  0x3c003183fc803000ull,	/* itof r3, r3                   ; nop */
  0x3de031830583b027ull,	/* fadd r3, r3, 0x3f000000       ; nop */
  0x540030c6bbcc01c0ull,	/* nop                           ; fmul r3, r3, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbec0000ull,	/* nop                           ; mov tmut, r3 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3de031833883e542ull,	/* add r3, rf21, 2               ; nop */
  0x3c002198788330c0ull,	/* min rf24, r3, rf3             ; nop */
  0x3c0031833883e158ull,	/* add r3, rf5, rf24             ; nop */
  0x3c003183fc803000ull,	/* itof r3, r3                   ; nop */
  0x3de031830583b027ull,	/* fadd r3, r3, 0x3f000000       ; nop */
  0x540030c6bbcc01c0ull,	/* nop                           ; fmul r3, r3, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbec0000ull,	/* nop                           ; mov tmut, r3 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3de031833883e543ull,	/* add r3, rf21, 3               ; nop */
  0x3c002199788330c0ull,	/* min rf25, r3, rf3             ; nop */
  0x3c0031833883e159ull,	/* add r3, rf5, rf25             ; nop */
  0x3c003183fc803000ull,	/* itof r3, r3                   ; nop */
  0x3de031830583b027ull,	/* fadd r3, r3, 0x3f000000       ; nop */
  0x540030c6bbcc01c0ull,	/* nop                           ; fmul r3, r3, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbec0000ull,	/* nop                           ; mov tmut, r3 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x0c003006bbf80589ull,	/* nop                           ; umul24 r0, rf22, rf9 */
  0x3c00219a38830500ull,	/* add rf26, r0, rf20            ; nop */
  0x0c003006bbf805c9ull,	/* nop                           ; umul24 r0, rf23, rf9 */
  0x3c00219b38830500ull,	/* add rf27, r0, rf20            ; nop */
  0x0c003006bbf80609ull,	/* nop                           ; umul24 r0, rf24, rf9 */
  0x3c00219c38830500ull,	/* add rf28, r0, rf20            ; nop */
  0x0c003006bbf80649ull,	/* nop                           ; umul24 r0, rf25, rf9 */
  0x3c00219d38830500ull,	/* add rf29, r0, rf20            ; nop */
  0x3c87b186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf30 */
  0x3c87f186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf31 */
  0x3c003186bb800000ull,	/* nop                           ; nop */
  0x64003006bbf8078bull,	/* nop                           ; fmul r0, rf30.l, rf11 */
  0x74003040f5f9878cull,	/* ftoin r0, r0                  ; fmul r1, rf30.h, rf12 */
  0x64003081f5f997cdull,	/* ftoin r1, r1                  ; fmul r2, rf31.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c8831817c8313c0ull,	/* shl r1, r1, rf15              ; nop                         ; ldtmu.rf32 */
  0x3c887180b6808000ull,	/* or r0, r0, r1                 ; nop                         ; ldtmu.rf33 */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3c00318bb6830440ull,	/* or tmud, r0, rf17             ; nop */
  0x3c003346bbf80680ull,	/* nop                           ; mov tmuau, rf26 */
  0x64003006bbf8080bull,	/* nop                           ; fmul r0, rf32.l, rf11 */
  0x74003040f5f9880cull,	/* ftoin r0, r0                  ; fmul r1, rf32.h, rf12 */
  0x64003081f5f9984dull,	/* ftoin r1, r1                  ; fmul r2, rf33.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c88b1817c8313c0ull,	/* shl r1, r1, rf15              ; nop                         ; ldtmu.rf34 */
  0x3c88f180b6808000ull,	/* or r0, r0, r1                 ; nop                         ; ldtmu.rf35 */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3c00318bb6830440ull,	/* or tmud, r0, rf17             ; nop */
  0x3c003346bbf806c0ull,	/* nop                           ; mov tmuau, rf27 */
  0x64003006bbf8088bull,	/* nop                           ; fmul r0, rf34.l, rf11 */
  0x74003040f5f9888cull,	/* ftoin r0, r0                  ; fmul r1, rf34.h, rf12 */
  0x64003081f5f998cdull,	/* ftoin r1, r1                  ; fmul r2, rf35.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c8931817c8313c0ull,	/* shl r1, r1, rf15              ; nop                         ; ldtmu.rf36 */
  0x3c897180b6808000ull,	/* or r0, r0, r1                 ; nop                         ; ldtmu.rf37 */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3c00318bb6830440ull,	/* or tmud, r0, rf17             ; nop */
  0x3c003346bbf80700ull,	/* nop                           ; mov tmuau, rf28 */
  0x64003006bbf8090bull,	/* nop                           ; fmul r0, rf36.l, rf11 */
  0x74003040f5f9890cull,	/* ftoin r0, r0                  ; fmul r1, rf36.h, rf12 */
  0x64003081f5f9994dull,	/* ftoin r1, r1                  ; fmul r2, rf37.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c0031817c8313c0ull,	/* shl r1, r1, rf15              ; nop */
  0x3c003180b6808000ull,	/* or r0, r0, r1                 ; nop */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3c00318bb6830440ull,	/* or tmud, r0, rf17             ; nop */
  0x3c003346bbf80740ull,	/* nop                           ; mov tmuau, rf29 */
  0x3c003186bb815000ull,	/* tmuwt -                       ; nop */
  0x3c203186bb800000ull,	/* nop                           ; nop                         ; thrsw */
  0x3c003186bb800000ull,	/* nop                           ; nop */
  0x3c003186bb800000ull,	/* nop                           ; nop */
};
static const uint64_t scale_full16[] = {
  0x3d807186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf1 */
  0x3d80f186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf3 */
  0x3d813186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf4 */
  0x3d817186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf5 */
  0x3d81b186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf6 */
  0x3d81f186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf7 */
  0x3d823186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf8 */
  0x3d827186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf9 */
  0x3d82b186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf10 */
  0x3d82f186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf11 */
  0x3d833186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf12 */
  0x3d837186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf13 */
  0x3d83b186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf14 */
  0x3d83f186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf15 */
  0x3d843186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf16 */
  0x3d847186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf17 */
  0x3c003186bb800000ull,	/* nop                           ; nop */
  0x3de031807c83e010ull,	/* shl r0, rf0, -16              ; nop */
  0x3de031807d83800cull,	/* shr r0, r0, 12                ; nop */
  0x3c003181bb802000ull,	/* eidx r1                       ; nop */
  0x3c00318038808000ull,	/* add r0, r0, r1                ; nop */
  0x3c00318078830040ull,	/* min r0, r0, rf1               ; nop */
  0x3de031817d83e010ull,	/* shr r1, rf0, -16              ; nop */
  0x3c00148238e06100ull,	/* add r2, rf4, r0               ; mov rf18, r0 */
  0x3c003182fc802000ull,	/* itof r2, r2                   ; nop */
  0x3de031820583a027ull,	/* fadd r2, r2, 0x3f000000       ; nop */
  0x540014c6bbc80180ull,	/* nop                           ; fmul rf19, r2, rf6 */
  0x3c0031807c83e48aull,	/* shl r0, rf18, rf10            ; nop */
  0x3c00219438830200ull,	/* add rf20, r0, rf8             ; nop */
  0x3de021957c839004ull,	/* shl rf21, r1, 4               ; nop */
  0x3de031833883e540ull,	/* add r3, rf21, 0               ; nop */
  0x3c002196788330c0ull,	/* min rf22, r3, rf3             ; nop */
  0x3c0031833883e156ull,	/* add r3, rf5, rf22             ; nop */
  0x3c003183fc803000ull,	/* itof r3, r3                   ; nop */
  0x3de031830583b027ull,	/* fadd r3, r3, 0x3f000000       ; nop */
  0x540030c6bbcc01c0ull,	/* nop                           ; fmul r3, r3, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbec0000ull,	/* nop                           ; mov tmut, r3 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3de031833883e541ull,	/* add r3, rf21, 1               ; nop */
  0x3c002197788330c0ull,	/* min rf23, r3, rf3             ; nop */
  0x3c0031833883e157ull,	/* add r3, rf5, rf23             ; nop */
  0x3c003183fc803000ull,	/* itof r3, r3                   ; nop */
  0x3de031830583b027ull,	/* fadd r3, r3, 0x3f000000       ; nop */
  0x540030c6bbcc01c0ull,	/* nop                           ; fmul r3, r3, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbec0000ull,	/* nop                           ; mov tmut, r3 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3de031833883e542ull,	/* add r3, rf21, 2               ; nop */
  0x3c002198788330c0ull,	/* min rf24, r3, rf3             ; nop */
  0x3c0031833883e158ull,	/* add r3, rf5, rf24             ; nop */
  0x3c003183fc803000ull,	/* itof r3, r3                   ; nop */
  0x3de031830583b027ull,	/* fadd r3, r3, 0x3f000000       ; nop */
  0x540030c6bbcc01c0ull,	/* nop                           ; fmul r3, r3, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbec0000ull,	/* nop                           ; mov tmut, r3 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3de031833883e543ull,	/* add r3, rf21, 3               ; nop */
  0x3c002199788330c0ull,	/* min rf25, r3, rf3             ; nop */
  0x3c0031833883e159ull,	/* add r3, rf5, rf25             ; nop */
  0x3c003183fc803000ull,	/* itof r3, r3                   ; nop */
  0x3de031830583b027ull,	/* fadd r3, r3, 0x3f000000       ; nop */
  0x540030c6bbcc01c0ull,	/* nop                           ; fmul r3, r3, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbec0000ull,	/* nop                           ; mov tmut, r3 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x0c003006bbf80589ull,	/* nop                           ; umul24 r0, rf22, rf9 */
  0x3c00219a38830500ull,	/* add rf26, r0, rf20            ; nop */
  0x0c003006bbf805c9ull,	/* nop                           ; umul24 r0, rf23, rf9 */
  0x3c00219b38830500ull,	/* add rf27, r0, rf20            ; nop */
  0x0c003006bbf80609ull,	/* nop                           ; umul24 r0, rf24, rf9 */
  0x3c00219c38830500ull,	/* add rf28, r0, rf20            ; nop */
  0x0c003006bbf80649ull,	/* nop                           ; umul24 r0, rf25, rf9 */
  0x3c00219d38830500ull,	/* add rf29, r0, rf20            ; nop */
  0x3c87b186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf30 */
  0x3c87f186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf31 */
  0x3c003186bb800000ull,	/* nop                           ; nop */
  0x64003006bbf8078bull,	/* nop                           ; fmul r0, rf30.l, rf11 */
  0x74003040f5f9878cull,	/* ftoin r0, r0                  ; fmul r1, rf30.h, rf12 */
  0x64003081f5f997cdull,	/* ftoin r1, r1                  ; fmul r2, rf31.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c8831817c8313c0ull,	/* shl r1, r1, rf15              ; nop                         ; ldtmu.rf32 */
  0x3c887180b6808000ull,	/* or r0, r0, r1                 ; nop                         ; ldtmu.rf33 */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3c00318bb6830440ull,	/* or tmud, r0, rf17             ; nop */
  0x3c003346bbf80680ull,	/* nop                           ; mov tmuau, rf26 */
  0x64003006bbf8080bull,	/* nop                           ; fmul r0, rf32.l, rf11 */
  0x74003040f5f9880cull,	/* ftoin r0, r0                  ; fmul r1, rf32.h, rf12 */
  0x64003081f5f9984dull,	/* ftoin r1, r1                  ; fmul r2, rf33.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c88b1817c8313c0ull,	/* shl r1, r1, rf15              ; nop                         ; ldtmu.rf34 */
  0x3c88f180b6808000ull,	/* or r0, r0, r1                 ; nop                         ; ldtmu.rf35 */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3c00318bb6830440ull,	/* or tmud, r0, rf17             ; nop */
  0x3c003346bbf806c0ull,	/* nop                           ; mov tmuau, rf27 */
  0x64003006bbf8088bull,	/* nop                           ; fmul r0, rf34.l, rf11 */
  0x74003040f5f9888cull,	/* ftoin r0, r0                  ; fmul r1, rf34.h, rf12 */
  0x64003081f5f998cdull,	/* ftoin r1, r1                  ; fmul r2, rf35.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c8931817c8313c0ull,	/* shl r1, r1, rf15              ; nop                         ; ldtmu.rf36 */
  0x3c897180b6808000ull,	/* or r0, r0, r1                 ; nop                         ; ldtmu.rf37 */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3c00318bb6830440ull,	/* or tmud, r0, rf17             ; nop */
  0x3c003346bbf80700ull,	/* nop                           ; mov tmuau, rf28 */
  0x64003006bbf8090bull,	/* nop                           ; fmul r0, rf36.l, rf11 */
  0x74003040f5f9890cull,	/* ftoin r0, r0                  ; fmul r1, rf36.h, rf12 */
  0x64003081f5f9994dull,	/* ftoin r1, r1                  ; fmul r2, rf37.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c0031817c8313c0ull,	/* shl r1, r1, rf15              ; nop */
  0x3c003180b6808000ull,	/* or r0, r0, r1                 ; nop */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3c00318bb6830440ull,	/* or tmud, r0, rf17             ; nop */
  0x3c003346bbf80740ull,	/* nop                           ; mov tmuau, rf29 */
  0x3de021953883e544ull,	/* add rf21, rf21, 4             ; nop */
  0x3de031833883e540ull,	/* add r3, rf21, 0               ; nop */
  0x3c002196788330c0ull,	/* min rf22, r3, rf3             ; nop */
  0x3c0031833883e156ull,	/* add r3, rf5, rf22             ; nop */
  0x3c003183fc803000ull,	/* itof r3, r3                   ; nop */
  0x3de031830583b027ull,	/* fadd r3, r3, 0x3f000000       ; nop */
  0x540030c6bbcc01c0ull,	/* nop                           ; fmul r3, r3, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbec0000ull,	/* nop                           ; mov tmut, r3 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3de031833883e541ull,	/* add r3, rf21, 1               ; nop */
  0x3c002197788330c0ull,	/* min rf23, r3, rf3             ; nop */
  0x3c0031833883e157ull,	/* add r3, rf5, rf23             ; nop */
  0x3c003183fc803000ull,	/* itof r3, r3                   ; nop */
  0x3de031830583b027ull,	/* fadd r3, r3, 0x3f000000       ; nop */
  0x540030c6bbcc01c0ull,	/* nop                           ; fmul r3, r3, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbec0000ull,	/* nop                           ; mov tmut, r3 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3de031833883e542ull,	/* add r3, rf21, 2               ; nop */
  0x3c002198788330c0ull,	/* min rf24, r3, rf3             ; nop */
  0x3c0031833883e158ull,	/* add r3, rf5, rf24             ; nop */
  0x3c003183fc803000ull,	/* itof r3, r3                   ; nop */
  0x3de031830583b027ull,	/* fadd r3, r3, 0x3f000000       ; nop */
  0x540030c6bbcc01c0ull,	/* nop                           ; fmul r3, r3, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbec0000ull,	/* nop                           ; mov tmut, r3 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3de031833883e543ull,	/* add r3, rf21, 3               ; nop */
  0x3c002199788330c0ull,	/* min rf25, r3, rf3             ; nop */
  0x3c0031833883e159ull,	/* add r3, rf5, rf25             ; nop */
  0x3c003183fc803000ull,	/* itof r3, r3                   ; nop */
  0x3de031830583b027ull,	/* fadd r3, r3, 0x3f000000       ; nop */
  0x540030c6bbcc01c0ull,	/* nop                           ; fmul r3, r3, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbec0000ull,	/* nop                           ; mov tmut, r3 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x0c003006bbf80589ull,	/* nop                           ; umul24 r0, rf22, rf9 */
  0x3c00219a38830500ull,	/* add rf26, r0, rf20            ; nop */
  0x0c003006bbf805c9ull,	/* nop                           ; umul24 r0, rf23, rf9 */
  0x3c00219b38830500ull,	/* add rf27, r0, rf20            ; nop */
  0x0c003006bbf80609ull,	/* nop                           ; umul24 r0, rf24, rf9 */
  0x3c00219c38830500ull,	/* add rf28, r0, rf20            ; nop */
  0x0c003006bbf80649ull,	/* nop                           ; umul24 r0, rf25, rf9 */
  0x3c00219d38830500ull,	/* add rf29, r0, rf20            ; nop */
  0x3c87b186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf30 */
  0x3c87f186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf31 */
  0x3c003186bb800000ull,	/* nop                           ; nop */
  0x64003006bbf8078bull,	/* nop                           ; fmul r0, rf30.l, rf11 */
  0x74003040f5f9878cull,	/* ftoin r0, r0                  ; fmul r1, rf30.h, rf12 */
  0x64003081f5f997cdull,	/* ftoin r1, r1                  ; fmul r2, rf31.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c8831817c8313c0ull,	/* shl r1, r1, rf15              ; nop                         ; ldtmu.rf32 */
  0x3c887180b6808000ull,	/* or r0, r0, r1                 ; nop                         ; ldtmu.rf33 */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3c00318bb6830440ull,	/* or tmud, r0, rf17             ; nop */
  0x3c003346bbf80680ull,	/* nop                           ; mov tmuau, rf26 */
  0x64003006bbf8080bull,	/* nop                           ; fmul r0, rf32.l, rf11 */
  0x74003040f5f9880cull,	/* ftoin r0, r0                  ; fmul r1, rf32.h, rf12 */
  0x64003081f5f9984dull,	/* ftoin r1, r1                  ; fmul r2, rf33.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c88b1817c8313c0ull,	/* shl r1, r1, rf15              ; nop                         ; ldtmu.rf34 */
  0x3c88f180b6808000ull,	/* or r0, r0, r1                 ; nop                         ; ldtmu.rf35 */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3c00318bb6830440ull,	/* or tmud, r0, rf17             ; nop */
  0x3c003346bbf806c0ull,	/* nop                           ; mov tmuau, rf27 */
  0x64003006bbf8088bull,	/* nop                           ; fmul r0, rf34.l, rf11 */
  0x74003040f5f9888cull,	/* ftoin r0, r0                  ; fmul r1, rf34.h, rf12 */
  0x64003081f5f998cdull,	/* ftoin r1, r1                  ; fmul r2, rf35.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c8931817c8313c0ull,	/* shl r1, r1, rf15              ; nop                         ; ldtmu.rf36 */
  0x3c897180b6808000ull,	/* or r0, r0, r1                 ; nop                         ; ldtmu.rf37 */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3c00318bb6830440ull,	/* or tmud, r0, rf17             ; nop */
  0x3c003346bbf80700ull,	/* nop                           ; mov tmuau, rf28 */
  0x64003006bbf8090bull,	/* nop                           ; fmul r0, rf36.l, rf11 */
  0x74003040f5f9890cull,	/* ftoin r0, r0                  ; fmul r1, rf36.h, rf12 */
  0x64003081f5f9994dull,	/* ftoin r1, r1                  ; fmul r2, rf37.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c0031817c8313c0ull,	/* shl r1, r1, rf15              ; nop */
  0x3c003180b6808000ull,	/* or r0, r0, r1                 ; nop */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3c00318bb6830440ull,	/* or tmud, r0, rf17             ; nop */
  0x3c003346bbf80740ull,	/* nop                           ; mov tmuau, rf29 */
  0x3de021953883e544ull,	/* add rf21, rf21, 4             ; nop */
  0x3de031833883e540ull,	/* add r3, rf21, 0               ; nop */
  0x3c002196788330c0ull,	/* min rf22, r3, rf3             ; nop */
  0x3c0031833883e156ull,	/* add r3, rf5, rf22             ; nop */
  0x3c003183fc803000ull,	/* itof r3, r3                   ; nop */
  0x3de031830583b027ull,	/* fadd r3, r3, 0x3f000000       ; nop */
  0x540030c6bbcc01c0ull,	/* nop                           ; fmul r3, r3, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbec0000ull,	/* nop                           ; mov tmut, r3 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3de031833883e541ull,	/* add r3, rf21, 1               ; nop */
  0x3c002197788330c0ull,	/* min rf23, r3, rf3             ; nop */
  0x3c0031833883e157ull,	/* add r3, rf5, rf23             ; nop */
  0x3c003183fc803000ull,	/* itof r3, r3                   ; nop */
  0x3de031830583b027ull,	/* fadd r3, r3, 0x3f000000       ; nop */
  0x540030c6bbcc01c0ull,	/* nop                           ; fmul r3, r3, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbec0000ull,	/* nop                           ; mov tmut, r3 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3de031833883e542ull,	/* add r3, rf21, 2               ; nop */
  0x3c002198788330c0ull,	/* min rf24, r3, rf3             ; nop */
  0x3c0031833883e158ull,	/* add r3, rf5, rf24             ; nop */
  0x3c003183fc803000ull,	/* itof r3, r3                   ; nop */
  0x3de031830583b027ull,	/* fadd r3, r3, 0x3f000000       ; nop */
  0x540030c6bbcc01c0ull,	/* nop                           ; fmul r3, r3, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbec0000ull,	/* nop                           ; mov tmut, r3 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3de031833883e543ull,	/* add r3, rf21, 3               ; nop */
  0x3c002199788330c0ull,	/* min rf25, r3, rf3             ; nop */
  0x3c0031833883e159ull,	/* add r3, rf5, rf25             ; nop */
  0x3c003183fc803000ull,	/* itof r3, r3                   ; nop */
  0x3de031830583b027ull,	/* fadd r3, r3, 0x3f000000       ; nop */
  0x540030c6bbcc01c0ull,	/* nop                           ; fmul r3, r3, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbec0000ull,	/* nop                           ; mov tmut, r3 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x0c003006bbf80589ull,	/* nop                           ; umul24 r0, rf22, rf9 */
  0x3c00219a38830500ull,	/* add rf26, r0, rf20            ; nop */
  0x0c003006bbf805c9ull,	/* nop                           ; umul24 r0, rf23, rf9 */
  0x3c00219b38830500ull,	/* add rf27, r0, rf20            ; nop */
  0x0c003006bbf80609ull,	/* nop                           ; umul24 r0, rf24, rf9 */
  0x3c00219c38830500ull,	/* add rf28, r0, rf20            ; nop */
  0x0c003006bbf80649ull,	/* nop                           ; umul24 r0, rf25, rf9 */
  0x3c00219d38830500ull,	/* add rf29, r0, rf20            ; nop */
  0x3c87b186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf30 */
  0x3c87f186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf31 */
  0x3c003186bb800000ull,	/* nop                           ; nop */
  0x64003006bbf8078bull,	/* nop                           ; fmul r0, rf30.l, rf11 */
  0x74003040f5f9878cull,	/* ftoin r0, r0                  ; fmul r1, rf30.h, rf12 */
  0x64003081f5f997cdull,	/* ftoin r1, r1                  ; fmul r2, rf31.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c8831817c8313c0ull,	/* shl r1, r1, rf15              ; nop                         ; ldtmu.rf32 */
  0x3c887180b6808000ull,	/* or r0, r0, r1                 ; nop                         ; ldtmu.rf33 */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3c00318bb6830440ull,	/* or tmud, r0, rf17             ; nop */
  0x3c003346bbf80680ull,	/* nop                           ; mov tmuau, rf26 */
  0x64003006bbf8080bull,	/* nop                           ; fmul r0, rf32.l, rf11 */
  0x74003040f5f9880cull,	/* ftoin r0, r0                  ; fmul r1, rf32.h, rf12 */
  0x64003081f5f9984dull,	/* ftoin r1, r1                  ; fmul r2, rf33.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c88b1817c8313c0ull,	/* shl r1, r1, rf15              ; nop                         ; ldtmu.rf34 */
  0x3c88f180b6808000ull,	/* or r0, r0, r1                 ; nop                         ; ldtmu.rf35 */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3c00318bb6830440ull,	/* or tmud, r0, rf17             ; nop */
  0x3c003346bbf806c0ull,	/* nop                           ; mov tmuau, rf27 */
  0x64003006bbf8088bull,	/* nop                           ; fmul r0, rf34.l, rf11 */
  0x74003040f5f9888cull,	/* ftoin r0, r0                  ; fmul r1, rf34.h, rf12 */
  0x64003081f5f998cdull,	/* ftoin r1, r1                  ; fmul r2, rf35.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c8931817c8313c0ull,	/* shl r1, r1, rf15              ; nop                         ; ldtmu.rf36 */
  0x3c897180b6808000ull,	/* or r0, r0, r1                 ; nop                         ; ldtmu.rf37 */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3c00318bb6830440ull,	/* or tmud, r0, rf17             ; nop */
  0x3c003346bbf80700ull,	/* nop                           ; mov tmuau, rf28 */
  0x64003006bbf8090bull,	/* nop                           ; fmul r0, rf36.l, rf11 */
  0x74003040f5f9890cull,	/* ftoin r0, r0                  ; fmul r1, rf36.h, rf12 */
  0x64003081f5f9994dull,	/* ftoin r1, r1                  ; fmul r2, rf37.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c0031817c8313c0ull,	/* shl r1, r1, rf15              ; nop */
  0x3c003180b6808000ull,	/* or r0, r0, r1                 ; nop */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3c00318bb6830440ull,	/* or tmud, r0, rf17             ; nop */
  0x3c003346bbf80740ull,	/* nop                           ; mov tmuau, rf29 */
  0x3de021953883e544ull,	/* add rf21, rf21, 4             ; nop */
  0x3de031833883e540ull,	/* add r3, rf21, 0               ; nop */
  0x3c002196788330c0ull,	/* min rf22, r3, rf3             ; nop */
  0x3c0031833883e156ull,	/* add r3, rf5, rf22             ; nop */
  0x3c003183fc803000ull,	/* itof r3, r3                   ; nop */
  0x3de031830583b027ull,	/* fadd r3, r3, 0x3f000000       ; nop */
  0x540030c6bbcc01c0ull,	/* nop                           ; fmul r3, r3, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbec0000ull,	/* nop                           ; mov tmut, r3 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3de031833883e541ull,	/* add r3, rf21, 1               ; nop */
  0x3c002197788330c0ull,	/* min rf23, r3, rf3             ; nop */
  0x3c0031833883e157ull,	/* add r3, rf5, rf23             ; nop */
  0x3c003183fc803000ull,	/* itof r3, r3                   ; nop */
  0x3de031830583b027ull,	/* fadd r3, r3, 0x3f000000       ; nop */
  0x540030c6bbcc01c0ull,	/* nop                           ; fmul r3, r3, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbec0000ull,	/* nop                           ; mov tmut, r3 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3de031833883e542ull,	/* add r3, rf21, 2               ; nop */
  0x3c002198788330c0ull,	/* min rf24, r3, rf3             ; nop */
  0x3c0031833883e158ull,	/* add r3, rf5, rf24             ; nop */
  0x3c003183fc803000ull,	/* itof r3, r3                   ; nop */
  0x3de031830583b027ull,	/* fadd r3, r3, 0x3f000000       ; nop */
  0x540030c6bbcc01c0ull,	/* nop                           ; fmul r3, r3, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbec0000ull,	/* nop                           ; mov tmut, r3 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3de031833883e543ull,	/* add r3, rf21, 3               ; nop */
  0x3c002199788330c0ull,	/* min rf25, r3, rf3             ; nop */
  0x3c0031833883e159ull,	/* add r3, rf5, rf25             ; nop */
  0x3c003183fc803000ull,	/* itof r3, r3                   ; nop */
  0x3de031830583b027ull,	/* fadd r3, r3, 0x3f000000       ; nop */
  0x540030c6bbcc01c0ull,	/* nop                           ; fmul r3, r3, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbec0000ull,	/* nop                           ; mov tmut, r3 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x0c003006bbf80589ull,	/* nop                           ; umul24 r0, rf22, rf9 */
  0x3c00219a38830500ull,	/* add rf26, r0, rf20            ; nop */
  0x0c003006bbf805c9ull,	/* nop                           ; umul24 r0, rf23, rf9 */
  0x3c00219b38830500ull,	/* add rf27, r0, rf20            ; nop */
  0x0c003006bbf80609ull,	/* nop                           ; umul24 r0, rf24, rf9 */
  0x3c00219c38830500ull,	/* add rf28, r0, rf20            ; nop */
  0x0c003006bbf80649ull,	/* nop                           ; umul24 r0, rf25, rf9 */
  0x3c00219d38830500ull,	/* add rf29, r0, rf20            ; nop */
  0x3c87b186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf30 */
  0x3c87f186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf31 */
  0x3c003186bb800000ull,	/* nop                           ; nop */
  0x64003006bbf8078bull,	/* nop                           ; fmul r0, rf30.l, rf11 */
  0x74003040f5f9878cull,	/* ftoin r0, r0                  ; fmul r1, rf30.h, rf12 */
  0x64003081f5f997cdull,	/* ftoin r1, r1                  ; fmul r2, rf31.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c8831817c8313c0ull,	/* shl r1, r1, rf15              ; nop                         ; ldtmu.rf32 */
  0x3c887180b6808000ull,	/* or r0, r0, r1                 ; nop                         ; ldtmu.rf33 */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3c00318bb6830440ull,	/* or tmud, r0, rf17             ; nop */
  0x3c003346bbf80680ull,	/* nop                           ; mov tmuau, rf26 */
  0x64003006bbf8080bull,	/* nop                           ; fmul r0, rf32.l, rf11 */
  0x74003040f5f9880cull,	/* ftoin r0, r0                  ; fmul r1, rf32.h, rf12 */
  0x64003081f5f9984dull,	/* ftoin r1, r1                  ; fmul r2, rf33.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c88b1817c8313c0ull,	/* shl r1, r1, rf15              ; nop                         ; ldtmu.rf34 */
  0x3c88f180b6808000ull,	/* or r0, r0, r1                 ; nop                         ; ldtmu.rf35 */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3c00318bb6830440ull,	/* or tmud, r0, rf17             ; nop */
  0x3c003346bbf806c0ull,	/* nop                           ; mov tmuau, rf27 */
  0x64003006bbf8088bull,	/* nop                           ; fmul r0, rf34.l, rf11 */
  0x74003040f5f9888cull,	/* ftoin r0, r0                  ; fmul r1, rf34.h, rf12 */
  0x64003081f5f998cdull,	/* ftoin r1, r1                  ; fmul r2, rf35.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c8931817c8313c0ull,	/* shl r1, r1, rf15              ; nop                         ; ldtmu.rf36 */
  0x3c897180b6808000ull,	/* or r0, r0, r1                 ; nop                         ; ldtmu.rf37 */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3c00318bb6830440ull,	/* or tmud, r0, rf17             ; nop */
  0x3c003346bbf80700ull,	/* nop                           ; mov tmuau, rf28 */
  0x64003006bbf8090bull,	/* nop                           ; fmul r0, rf36.l, rf11 */
  0x74003040f5f9890cull,	/* ftoin r0, r0                  ; fmul r1, rf36.h, rf12 */
  0x64003081f5f9994dull,	/* ftoin r1, r1                  ; fmul r2, rf37.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c0031817c8313c0ull,	/* shl r1, r1, rf15              ; nop */
  0x3c003180b6808000ull,	/* or r0, r0, r1                 ; nop */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3c00318bb6830440ull,	/* or tmud, r0, rf17             ; nop */
  0x3c003346bbf80740ull,	/* nop                           ; mov tmuau, rf29 */
  0x3c003186bb815000ull,	/* tmuwt -                       ; nop */
  0x3c203186bb800000ull,	/* nop                           ; nop                         ; thrsw */
  0x3c003186bb800000ull,	/* nop                           ; nop */
  0x3c003186bb800000ull,	/* nop                           ; nop */
};
static const uint64_t scale_full32[] = {
  0x3d807186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf1 */
  0x3d80f186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf3 */
  0x3d813186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf4 */
  0x3d817186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf5 */
  0x3d81b186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf6 */
  0x3d81f186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf7 */
  0x3d823186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf8 */
  0x3d827186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf9 */
  0x3d82b186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf10 */
  0x3d82f186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf11 */
  0x3d833186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf12 */
  0x3d837186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf13 */
  0x3d83b186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf14 */
  0x3d83f186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf15 */
  0x3d843186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf16 */
  0x3d847186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf17 */
  0x3c003186bb800000ull,	/* nop                           ; nop */
  0x3de031807c83e010ull,	/* shl r0, rf0, -16              ; nop */
  0x3de031807d83800cull,	/* shr r0, r0, 12                ; nop */
  0x3c003181bb802000ull,	/* eidx r1                       ; nop */
  0x3c00318038808000ull,	/* add r0, r0, r1                ; nop */
  0x3c00318078830040ull,	/* min r0, r0, rf1               ; nop */
  0x3de031817d83e010ull,	/* shr r1, rf0, -16              ; nop */
  0x3c00148238e06100ull,	/* add r2, rf4, r0               ; mov rf18, r0 */
  0x3c003182fc802000ull,	/* itof r2, r2                   ; nop */
  0x3de031820583a027ull,	/* fadd r2, r2, 0x3f000000       ; nop */
  0x540014c6bbc80180ull,	/* nop                           ; fmul rf19, r2, rf6 */
  0x3c0031807c83e48aull,	/* shl r0, rf18, rf10            ; nop */
  0x3c00219438830200ull,	/* add rf20, r0, rf8             ; nop */
  0x3de021957c839005ull,	/* shl rf21, r1, 5               ; nop */
  0x3de031833883e540ull,	/* add r3, rf21, 0               ; nop */
  0x3c002196788330c0ull,	/* min rf22, r3, rf3             ; nop */
  0x3c0031833883e156ull,	/* add r3, rf5, rf22             ; nop */
  0x3c003183fc803000ull,	/* itof r3, r3                   ; nop */
  0x3de031830583b027ull,	/* fadd r3, r3, 0x3f000000       ; nop */
  0x540030c6bbcc01c0ull,	/* nop                           ; fmul r3, r3, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbec0000ull,	/* nop                           ; mov tmut, r3 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3de031833883e541ull,	/* add r3, rf21, 1               ; nop */
  0x3c002197788330c0ull,	/* min rf23, r3, rf3             ; nop */
  0x3c0031833883e157ull,	/* add r3, rf5, rf23             ; nop */
  0x3c003183fc803000ull,	/* itof r3, r3                   ; nop */
  0x3de031830583b027ull,	/* fadd r3, r3, 0x3f000000       ; nop */
  0x540030c6bbcc01c0ull,	/* nop                           ; fmul r3, r3, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbec0000ull,	/* nop                           ; mov tmut, r3 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3de031833883e542ull,	/* add r3, rf21, 2               ; nop */
  0x3c002198788330c0ull,	/* min rf24, r3, rf3             ; nop */
  0x3c0031833883e158ull,	/* add r3, rf5, rf24             ; nop */
  0x3c003183fc803000ull,	/* itof r3, r3                   ; nop */
  0x3de031830583b027ull,	/* fadd r3, r3, 0x3f000000       ; nop */
  0x540030c6bbcc01c0ull,	/* nop                           ; fmul r3, r3, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbec0000ull,	/* nop                           ; mov tmut, r3 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3de031833883e543ull,	/* add r3, rf21, 3               ; nop */
  0x3c002199788330c0ull,	/* min rf25, r3, rf3             ; nop */
  0x3c0031833883e159ull,	/* add r3, rf5, rf25             ; nop */
  0x3c003183fc803000ull,	/* itof r3, r3                   ; nop */
  0x3de031830583b027ull,	/* fadd r3, r3, 0x3f000000       ; nop */
  0x540030c6bbcc01c0ull,	/* nop                           ; fmul r3, r3, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbec0000ull,	/* nop                           ; mov tmut, r3 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x0c003006bbf80589ull,	/* nop                           ; umul24 r0, rf22, rf9 */
  0x3c00219a38830500ull,	/* add rf26, r0, rf20            ; nop */
  0x0c003006bbf805c9ull,	/* nop                           ; umul24 r0, rf23, rf9 */
  0x3c00219b38830500ull,	/* add rf27, r0, rf20            ; nop */
  0x0c003006bbf80609ull,	/* nop                           ; umul24 r0, rf24, rf9 */
  0x3c00219c38830500ull,	/* add rf28, r0, rf20            ; nop */
  0x0c003006bbf80649ull,	/* nop                           ; umul24 r0, rf25, rf9 */
  0x3c00219d38830500ull,	/* add rf29, r0, rf20            ; nop */
  0x3c87b186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf30 */
  0x3c87f186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf31 */
  0x3c003186bb800000ull,	/* nop                           ; nop */
  0x64003006bbf8078bull,	/* nop                           ; fmul r0, rf30.l, rf11 */
  0x74003040f5f9878cull,	/* ftoin r0, r0                  ; fmul r1, rf30.h, rf12 */
  0x64003081f5f997cdull,	/* ftoin r1, r1                  ; fmul r2, rf31.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c8831817c8313c0ull,	/* shl r1, r1, rf15              ; nop                         ; ldtmu.rf32 */
  0x3c887180b6808000ull,	/* or r0, r0, r1                 ; nop                         ; ldtmu.rf33 */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3c00318bb6830440ull,	/* or tmud, r0, rf17             ; nop */
  0x3c003346bbf80680ull,	/* nop                           ; mov tmuau, rf26 */
  0x64003006bbf8080bull,	/* nop                           ; fmul r0, rf32.l, rf11 */
  0x74003040f5f9880cull,	/* ftoin r0, r0                  ; fmul r1, rf32.h, rf12 */
  0x64003081f5f9984dull,	/* ftoin r1, r1                  ; fmul r2, rf33.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c88b1817c8313c0ull,	/* shl r1, r1, rf15              ; nop                         ; ldtmu.rf34 */
  0x3c88f180b6808000ull,	/* or r0, r0, r1                 ; nop                         ; ldtmu.rf35 */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3c00318bb6830440ull,	/* or tmud, r0, rf17             ; nop */
  0x3c003346bbf806c0ull,	/* nop                           ; mov tmuau, rf27 */
  0x64003006bbf8088bull,	/* nop                           ; fmul r0, rf34.l, rf11 */
  0x74003040f5f9888cull,	/* ftoin r0, r0                  ; fmul r1, rf34.h, rf12 */
  0x64003081f5f998cdull,	/* ftoin r1, r1                  ; fmul r2, rf35.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c8931817c8313c0ull,	/* shl r1, r1, rf15              ; nop                         ; ldtmu.rf36 */
  0x3c897180b6808000ull,	/* or r0, r0, r1                 ; nop                         ; ldtmu.rf37 */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3c00318bb6830440ull,	/* or tmud, r0, rf17             ; nop */
  0x3c003346bbf80700ull,	/* nop                           ; mov tmuau, rf28 */
  0x64003006bbf8090bull,	/* nop                           ; fmul r0, rf36.l, rf11 */
  0x74003040f5f9890cull,	/* ftoin r0, r0                  ; fmul r1, rf36.h, rf12 */
  0x64003081f5f9994dull,	/* ftoin r1, r1                  ; fmul r2, rf37.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c0031817c8313c0ull,	/* shl r1, r1, rf15              ; nop */
  0x3c003180b6808000ull,	/* or r0, r0, r1                 ; nop */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3c00318bb6830440ull,	/* or tmud, r0, rf17             ; nop */
  0x3c003346bbf80740ull,	/* nop                           ; mov tmuau, rf29 */
  0x3de021953883e544ull,	/* add rf21, rf21, 4             ; nop */
  0x3de031833883e540ull,	/* add r3, rf21, 0               ; nop */
  0x3c002196788330c0ull,	/* min rf22, r3, rf3             ; nop */
  0x3c0031833883e156ull,	/* add r3, rf5, rf22             ; nop */
  0x3c003183fc803000ull,	/* itof r3, r3                   ; nop */
  0x3de031830583b027ull,	/* fadd r3, r3, 0x3f000000       ; nop */
  0x540030c6bbcc01c0ull,	/* nop                           ; fmul r3, r3, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbec0000ull,	/* nop                           ; mov tmut, r3 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3de031833883e541ull,	/* add r3, rf21, 1               ; nop */
  0x3c002197788330c0ull,	/* min rf23, r3, rf3             ; nop */
  0x3c0031833883e157ull,	/* add r3, rf5, rf23             ; nop */
  0x3c003183fc803000ull,	/* itof r3, r3                   ; nop */
  0x3de031830583b027ull,	/* fadd r3, r3, 0x3f000000       ; nop */
  0x540030c6bbcc01c0ull,	/* nop                           ; fmul r3, r3, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbec0000ull,	/* nop                           ; mov tmut, r3 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3de031833883e542ull,	/* add r3, rf21, 2               ; nop */
  0x3c002198788330c0ull,	/* min rf24, r3, rf3             ; nop */
  0x3c0031833883e158ull,	/* add r3, rf5, rf24             ; nop */
  0x3c003183fc803000ull,	/* itof r3, r3                   ; nop */
  0x3de031830583b027ull,	/* fadd r3, r3, 0x3f000000       ; nop */
  0x540030c6bbcc01c0ull,	/* nop                           ; fmul r3, r3, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbec0000ull,	/* nop                           ; mov tmut, r3 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3de031833883e543ull,	/* add r3, rf21, 3               ; nop */
  0x3c002199788330c0ull,	/* min rf25, r3, rf3             ; nop */
  0x3c0031833883e159ull,	/* add r3, rf5, rf25             ; nop */
  0x3c003183fc803000ull,	/* itof r3, r3                   ; nop */
  0x3de031830583b027ull,	/* fadd r3, r3, 0x3f000000       ; nop */
  0x540030c6bbcc01c0ull,	/* nop                           ; fmul r3, r3, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbec0000ull,	/* nop                           ; mov tmut, r3 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x0c003006bbf80589ull,	/* nop                           ; umul24 r0, rf22, rf9 */
  0x3c00219a38830500ull,	/* add rf26, r0, rf20            ; nop */
  0x0c003006bbf805c9ull,	/* nop                           ; umul24 r0, rf23, rf9 */
  0x3c00219b38830500ull,	/* add rf27, r0, rf20            ; nop */
  0x0c003006bbf80609ull,	/* nop                           ; umul24 r0, rf24, rf9 */
  0x3c00219c38830500ull,	/* add rf28, r0, rf20            ; nop */
  0x0c003006bbf80649ull,	/* nop                           ; umul24 r0, rf25, rf9 */
  0x3c00219d38830500ull,	/* add rf29, r0, rf20            ; nop */
  0x3c87b186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf30 */
  0x3c87f186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf31 */
  0x3c003186bb800000ull,	/* nop                           ; nop */
  0x64003006bbf8078bull,	/* nop                           ; fmul r0, rf30.l, rf11 */
  0x74003040f5f9878cull,	/* ftoin r0, r0                  ; fmul r1, rf30.h, rf12 */
  0x64003081f5f997cdull,	/* ftoin r1, r1                  ; fmul r2, rf31.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c8831817c8313c0ull,	/* shl r1, r1, rf15              ; nop                         ; ldtmu.rf32 */
  0x3c887180b6808000ull,	/* or r0, r0, r1                 ; nop                         ; ldtmu.rf33 */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3c00318bb6830440ull,	/* or tmud, r0, rf17             ; nop */
  0x3c003346bbf80680ull,	/* nop                           ; mov tmuau, rf26 */
  0x64003006bbf8080bull,	/* nop                           ; fmul r0, rf32.l, rf11 */
  0x74003040f5f9880cull,	/* ftoin r0, r0                  ; fmul r1, rf32.h, rf12 */
  0x64003081f5f9984dull,	/* ftoin r1, r1                  ; fmul r2, rf33.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c88b1817c8313c0ull,	/* shl r1, r1, rf15              ; nop                         ; ldtmu.rf34 */
  0x3c88f180b6808000ull,	/* or r0, r0, r1                 ; nop                         ; ldtmu.rf35 */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3c00318bb6830440ull,	/* or tmud, r0, rf17             ; nop */
  0x3c003346bbf806c0ull,	/* nop                           ; mov tmuau, rf27 */
  0x64003006bbf8088bull,	/* nop                           ; fmul r0, rf34.l, rf11 */
  0x74003040f5f9888cull,	/* ftoin r0, r0                  ; fmul r1, rf34.h, rf12 */
  0x64003081f5f998cdull,	/* ftoin r1, r1                  ; fmul r2, rf35.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c8931817c8313c0ull,	/* shl r1, r1, rf15              ; nop                         ; ldtmu.rf36 */
  0x3c897180b6808000ull,	/* or r0, r0, r1                 ; nop                         ; ldtmu.rf37 */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3c00318bb6830440ull,	/* or tmud, r0, rf17             ; nop */
  0x3c003346bbf80700ull,	/* nop                           ; mov tmuau, rf28 */
  0x64003006bbf8090bull,	/* nop                           ; fmul r0, rf36.l, rf11 */
  0x74003040f5f9890cull,	/* ftoin r0, r0                  ; fmul r1, rf36.h, rf12 */
  0x64003081f5f9994dull,	/* ftoin r1, r1                  ; fmul r2, rf37.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c0031817c8313c0ull,	/* shl r1, r1, rf15              ; nop */
  0x3c003180b6808000ull,	/* or r0, r0, r1                 ; nop */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3c00318bb6830440ull,	/* or tmud, r0, rf17             ; nop */
  0x3c003346bbf80740ull,	/* nop                           ; mov tmuau, rf29 */
  0x3de021953883e544ull,	/* add rf21, rf21, 4             ; nop */
  0x3de031833883e540ull,	/* add r3, rf21, 0               ; nop */
  0x3c002196788330c0ull,	/* min rf22, r3, rf3             ; nop */
  0x3c0031833883e156ull,	/* add r3, rf5, rf22             ; nop */
  0x3c003183fc803000ull,	/* itof r3, r3                   ; nop */
  0x3de031830583b027ull,	/* fadd r3, r3, 0x3f000000       ; nop */
  0x540030c6bbcc01c0ull,	/* nop                           ; fmul r3, r3, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbec0000ull,	/* nop                           ; mov tmut, r3 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3de031833883e541ull,	/* add r3, rf21, 1               ; nop */
  0x3c002197788330c0ull,	/* min rf23, r3, rf3             ; nop */
  0x3c0031833883e157ull,	/* add r3, rf5, rf23             ; nop */
  0x3c003183fc803000ull,	/* itof r3, r3                   ; nop */
  0x3de031830583b027ull,	/* fadd r3, r3, 0x3f000000       ; nop */
  0x540030c6bbcc01c0ull,	/* nop                           ; fmul r3, r3, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbec0000ull,	/* nop                           ; mov tmut, r3 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3de031833883e542ull,	/* add r3, rf21, 2               ; nop */
  0x3c002198788330c0ull,	/* min rf24, r3, rf3             ; nop */
  0x3c0031833883e158ull,	/* add r3, rf5, rf24             ; nop */
  0x3c003183fc803000ull,	/* itof r3, r3                   ; nop */
  0x3de031830583b027ull,	/* fadd r3, r3, 0x3f000000       ; nop */
  0x540030c6bbcc01c0ull,	/* nop                           ; fmul r3, r3, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbec0000ull,	/* nop                           ; mov tmut, r3 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3de031833883e543ull,	/* add r3, rf21, 3               ; nop */
  0x3c002199788330c0ull,	/* min rf25, r3, rf3             ; nop */
  0x3c0031833883e159ull,	/* add r3, rf5, rf25             ; nop */
  0x3c003183fc803000ull,	/* itof r3, r3                   ; nop */
  0x3de031830583b027ull,	/* fadd r3, r3, 0x3f000000       ; nop */
  0x540030c6bbcc01c0ull,	/* nop                           ; fmul r3, r3, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbec0000ull,	/* nop                           ; mov tmut, r3 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x0c003006bbf80589ull,	/* nop                           ; umul24 r0, rf22, rf9 */
  0x3c00219a38830500ull,	/* add rf26, r0, rf20            ; nop */
  0x0c003006bbf805c9ull,	/* nop                           ; umul24 r0, rf23, rf9 */
  0x3c00219b38830500ull,	/* add rf27, r0, rf20            ; nop */
  0x0c003006bbf80609ull,	/* nop                           ; umul24 r0, rf24, rf9 */
  0x3c00219c38830500ull,	/* add rf28, r0, rf20            ; nop */
  0x0c003006bbf80649ull,	/* nop                           ; umul24 r0, rf25, rf9 */
  0x3c00219d38830500ull,	/* add rf29, r0, rf20            ; nop */
  0x3c87b186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf30 */
  0x3c87f186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf31 */
  0x3c003186bb800000ull,	/* nop                           ; nop */
  0x64003006bbf8078bull,	/* nop                           ; fmul r0, rf30.l, rf11 */
  0x74003040f5f9878cull,	/* ftoin r0, r0                  ; fmul r1, rf30.h, rf12 */
  0x64003081f5f997cdull,	/* ftoin r1, r1                  ; fmul r2, rf31.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c8831817c8313c0ull,	/* shl r1, r1, rf15              ; nop                         ; ldtmu.rf32 */
  0x3c887180b6808000ull,	/* or r0, r0, r1                 ; nop                         ; ldtmu.rf33 */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3c00318bb6830440ull,	/* or tmud, r0, rf17             ; nop */
  0x3c003346bbf80680ull,	/* nop                           ; mov tmuau, rf26 */
  0x64003006bbf8080bull,	/* nop                           ; fmul r0, rf32.l, rf11 */
  0x74003040f5f9880cull,	/* ftoin r0, r0                  ; fmul r1, rf32.h, rf12 */
  0x64003081f5f9984dull,	/* ftoin r1, r1                  ; fmul r2, rf33.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c88b1817c8313c0ull,	/* shl r1, r1, rf15              ; nop                         ; ldtmu.rf34 */
  0x3c88f180b6808000ull,	/* or r0, r0, r1                 ; nop                         ; ldtmu.rf35 */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3c00318bb6830440ull,	/* or tmud, r0, rf17             ; nop */
  0x3c003346bbf806c0ull,	/* nop                           ; mov tmuau, rf27 */
  0x64003006bbf8088bull,	/* nop                           ; fmul r0, rf34.l, rf11 */
  0x74003040f5f9888cull,	/* ftoin r0, r0                  ; fmul r1, rf34.h, rf12 */
  0x64003081f5f998cdull,	/* ftoin r1, r1                  ; fmul r2, rf35.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c8931817c8313c0ull,	/* shl r1, r1, rf15              ; nop                         ; ldtmu.rf36 */
  0x3c897180b6808000ull,	/* or r0, r0, r1                 ; nop                         ; ldtmu.rf37 */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3c00318bb6830440ull,	/* or tmud, r0, rf17             ; nop */
  0x3c003346bbf80700ull,	/* nop                           ; mov tmuau, rf28 */
  0x64003006bbf8090bull,	/* nop                           ; fmul r0, rf36.l, rf11 */
  0x74003040f5f9890cull,	/* ftoin r0, r0                  ; fmul r1, rf36.h, rf12 */
  0x64003081f5f9994dull,	/* ftoin r1, r1                  ; fmul r2, rf37.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c0031817c8313c0ull,	/* shl r1, r1, rf15              ; nop */
  0x3c003180b6808000ull,	/* or r0, r0, r1                 ; nop */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3c00318bb6830440ull,	/* or tmud, r0, rf17             ; nop */
  0x3c003346bbf80740ull,	/* nop                           ; mov tmuau, rf29 */
  0x3de021953883e544ull,	/* add rf21, rf21, 4             ; nop */
  0x3de031833883e540ull,	/* add r3, rf21, 0               ; nop */
  0x3c002196788330c0ull,	/* min rf22, r3, rf3             ; nop */
  0x3c0031833883e156ull,	/* add r3, rf5, rf22             ; nop */
  0x3c003183fc803000ull,	/* itof r3, r3                   ; nop */
  0x3de031830583b027ull,	/* fadd r3, r3, 0x3f000000       ; nop */
  0x540030c6bbcc01c0ull,	/* nop                           ; fmul r3, r3, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbec0000ull,	/* nop                           ; mov tmut, r3 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3de031833883e541ull,	/* add r3, rf21, 1               ; nop */
  0x3c002197788330c0ull,	/* min rf23, r3, rf3             ; nop */
  0x3c0031833883e157ull,	/* add r3, rf5, rf23             ; nop */
  0x3c003183fc803000ull,	/* itof r3, r3                   ; nop */
  0x3de031830583b027ull,	/* fadd r3, r3, 0x3f000000       ; nop */
  0x540030c6bbcc01c0ull,	/* nop                           ; fmul r3, r3, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbec0000ull,	/* nop                           ; mov tmut, r3 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3de031833883e542ull,	/* add r3, rf21, 2               ; nop */
  0x3c002198788330c0ull,	/* min rf24, r3, rf3             ; nop */
  0x3c0031833883e158ull,	/* add r3, rf5, rf24             ; nop */
  0x3c003183fc803000ull,	/* itof r3, r3                   ; nop */
  0x3de031830583b027ull,	/* fadd r3, r3, 0x3f000000       ; nop */
  0x540030c6bbcc01c0ull,	/* nop                           ; fmul r3, r3, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbec0000ull,	/* nop                           ; mov tmut, r3 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3de031833883e543ull,	/* add r3, rf21, 3               ; nop */
  0x3c002199788330c0ull,	/* min rf25, r3, rf3             ; nop */
  0x3c0031833883e159ull,	/* add r3, rf5, rf25             ; nop */
  0x3c003183fc803000ull,	/* itof r3, r3                   ; nop */
  0x3de031830583b027ull,	/* fadd r3, r3, 0x3f000000       ; nop */
  0x540030c6bbcc01c0ull,	/* nop                           ; fmul r3, r3, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbec0000ull,	/* nop                           ; mov tmut, r3 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x0c003006bbf80589ull,	/* nop                           ; umul24 r0, rf22, rf9 */
  0x3c00219a38830500ull,	/* add rf26, r0, rf20            ; nop */
  0x0c003006bbf805c9ull,	/* nop                           ; umul24 r0, rf23, rf9 */
  0x3c00219b38830500ull,	/* add rf27, r0, rf20            ; nop */
  0x0c003006bbf80609ull,	/* nop                           ; umul24 r0, rf24, rf9 */
  0x3c00219c38830500ull,	/* add rf28, r0, rf20            ; nop */
  0x0c003006bbf80649ull,	/* nop                           ; umul24 r0, rf25, rf9 */
  0x3c00219d38830500ull,	/* add rf29, r0, rf20            ; nop */
  0x3c87b186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf30 */
  0x3c87f186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf31 */
  0x3c003186bb800000ull,	/* nop                           ; nop */
  0x64003006bbf8078bull,	/* nop                           ; fmul r0, rf30.l, rf11 */
  0x74003040f5f9878cull,	/* ftoin r0, r0                  ; fmul r1, rf30.h, rf12 */
  0x64003081f5f997cdull,	/* ftoin r1, r1                  ; fmul r2, rf31.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c8831817c8313c0ull,	/* shl r1, r1, rf15              ; nop                         ; ldtmu.rf32 */
  0x3c887180b6808000ull,	/* or r0, r0, r1                 ; nop                         ; ldtmu.rf33 */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3c00318bb6830440ull,	/* or tmud, r0, rf17             ; nop */
  0x3c003346bbf80680ull,	/* nop                           ; mov tmuau, rf26 */
  0x64003006bbf8080bull,	/* nop                           ; fmul r0, rf32.l, rf11 */
  0x74003040f5f9880cull,	/* ftoin r0, r0                  ; fmul r1, rf32.h, rf12 */
  0x64003081f5f9984dull,	/* ftoin r1, r1                  ; fmul r2, rf33.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c88b1817c8313c0ull,	/* shl r1, r1, rf15              ; nop                         ; ldtmu.rf34 */
  0x3c88f180b6808000ull,	/* or r0, r0, r1                 ; nop                         ; ldtmu.rf35 */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3c00318bb6830440ull,	/* or tmud, r0, rf17             ; nop */
  0x3c003346bbf806c0ull,	/* nop                           ; mov tmuau, rf27 */
  0x64003006bbf8088bull,	/* nop                           ; fmul r0, rf34.l, rf11 */
  0x74003040f5f9888cull,	/* ftoin r0, r0                  ; fmul r1, rf34.h, rf12 */
  0x64003081f5f998cdull,	/* ftoin r1, r1                  ; fmul r2, rf35.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c8931817c8313c0ull,	/* shl r1, r1, rf15              ; nop                         ; ldtmu.rf36 */
  0x3c897180b6808000ull,	/* or r0, r0, r1                 ; nop                         ; ldtmu.rf37 */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3c00318bb6830440ull,	/* or tmud, r0, rf17             ; nop */
  0x3c003346bbf80700ull,	/* nop                           ; mov tmuau, rf28 */
  0x64003006bbf8090bull,	/* nop                           ; fmul r0, rf36.l, rf11 */
  0x74003040f5f9890cull,	/* ftoin r0, r0                  ; fmul r1, rf36.h, rf12 */
  0x64003081f5f9994dull,	/* ftoin r1, r1                  ; fmul r2, rf37.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c0031817c8313c0ull,	/* shl r1, r1, rf15              ; nop */
  0x3c003180b6808000ull,	/* or r0, r0, r1                 ; nop */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3c00318bb6830440ull,	/* or tmud, r0, rf17             ; nop */
  0x3c003346bbf80740ull,	/* nop                           ; mov tmuau, rf29 */
  0x3de021953883e544ull,	/* add rf21, rf21, 4             ; nop */
  0x3de031833883e540ull,	/* add r3, rf21, 0               ; nop */
  0x3c002196788330c0ull,	/* min rf22, r3, rf3             ; nop */
  0x3c0031833883e156ull,	/* add r3, rf5, rf22             ; nop */
  0x3c003183fc803000ull,	/* itof r3, r3                   ; nop */
  0x3de031830583b027ull,	/* fadd r3, r3, 0x3f000000       ; nop */
  0x540030c6bbcc01c0ull,	/* nop                           ; fmul r3, r3, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbec0000ull,	/* nop                           ; mov tmut, r3 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3de031833883e541ull,	/* add r3, rf21, 1               ; nop */
  0x3c002197788330c0ull,	/* min rf23, r3, rf3             ; nop */
  0x3c0031833883e157ull,	/* add r3, rf5, rf23             ; nop */
  0x3c003183fc803000ull,	/* itof r3, r3                   ; nop */
  0x3de031830583b027ull,	/* fadd r3, r3, 0x3f000000       ; nop */
  0x540030c6bbcc01c0ull,	/* nop                           ; fmul r3, r3, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbec0000ull,	/* nop                           ; mov tmut, r3 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3de031833883e542ull,	/* add r3, rf21, 2               ; nop */
  0x3c002198788330c0ull,	/* min rf24, r3, rf3             ; nop */
  0x3c0031833883e158ull,	/* add r3, rf5, rf24             ; nop */
  0x3c003183fc803000ull,	/* itof r3, r3                   ; nop */
  0x3de031830583b027ull,	/* fadd r3, r3, 0x3f000000       ; nop */
  0x540030c6bbcc01c0ull,	/* nop                           ; fmul r3, r3, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbec0000ull,	/* nop                           ; mov tmut, r3 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3de031833883e543ull,	/* add r3, rf21, 3               ; nop */
  0x3c002199788330c0ull,	/* min rf25, r3, rf3             ; nop */
  0x3c0031833883e159ull,	/* add r3, rf5, rf25             ; nop */
  0x3c003183fc803000ull,	/* itof r3, r3                   ; nop */
  0x3de031830583b027ull,	/* fadd r3, r3, 0x3f000000       ; nop */
  0x540030c6bbcc01c0ull,	/* nop                           ; fmul r3, r3, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbec0000ull,	/* nop                           ; mov tmut, r3 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x0c003006bbf80589ull,	/* nop                           ; umul24 r0, rf22, rf9 */
  0x3c00219a38830500ull,	/* add rf26, r0, rf20            ; nop */
  0x0c003006bbf805c9ull,	/* nop                           ; umul24 r0, rf23, rf9 */
  0x3c00219b38830500ull,	/* add rf27, r0, rf20            ; nop */
  0x0c003006bbf80609ull,	/* nop                           ; umul24 r0, rf24, rf9 */
  0x3c00219c38830500ull,	/* add rf28, r0, rf20            ; nop */
  0x0c003006bbf80649ull,	/* nop                           ; umul24 r0, rf25, rf9 */
  0x3c00219d38830500ull,	/* add rf29, r0, rf20            ; nop */
  0x3c87b186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf30 */
  0x3c87f186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf31 */
  0x3c003186bb800000ull,	/* nop                           ; nop */
  0x64003006bbf8078bull,	/* nop                           ; fmul r0, rf30.l, rf11 */
  0x74003040f5f9878cull,	/* ftoin r0, r0                  ; fmul r1, rf30.h, rf12 */
  0x64003081f5f997cdull,	/* ftoin r1, r1                  ; fmul r2, rf31.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c8831817c8313c0ull,	/* shl r1, r1, rf15              ; nop                         ; ldtmu.rf32 */
  0x3c887180b6808000ull,	/* or r0, r0, r1                 ; nop                         ; ldtmu.rf33 */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3c00318bb6830440ull,	/* or tmud, r0, rf17             ; nop */
  0x3c003346bbf80680ull,	/* nop                           ; mov tmuau, rf26 */
  0x64003006bbf8080bull,	/* nop                           ; fmul r0, rf32.l, rf11 */
  0x74003040f5f9880cull,	/* ftoin r0, r0                  ; fmul r1, rf32.h, rf12 */
  0x64003081f5f9984dull,	/* ftoin r1, r1                  ; fmul r2, rf33.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c88b1817c8313c0ull,	/* shl r1, r1, rf15              ; nop                         ; ldtmu.rf34 */
  0x3c88f180b6808000ull,	/* or r0, r0, r1                 ; nop                         ; ldtmu.rf35 */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3c00318bb6830440ull,	/* or tmud, r0, rf17             ; nop */
  0x3c003346bbf806c0ull,	/* nop                           ; mov tmuau, rf27 */
  0x64003006bbf8088bull,	/* nop                           ; fmul r0, rf34.l, rf11 */
  0x74003040f5f9888cull,	/* ftoin r0, r0                  ; fmul r1, rf34.h, rf12 */
  0x64003081f5f998cdull,	/* ftoin r1, r1                  ; fmul r2, rf35.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c8931817c8313c0ull,	/* shl r1, r1, rf15              ; nop                         ; ldtmu.rf36 */
  0x3c897180b6808000ull,	/* or r0, r0, r1                 ; nop                         ; ldtmu.rf37 */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3c00318bb6830440ull,	/* or tmud, r0, rf17             ; nop */
  0x3c003346bbf80700ull,	/* nop                           ; mov tmuau, rf28 */
  0x64003006bbf8090bull,	/* nop                           ; fmul r0, rf36.l, rf11 */
  0x74003040f5f9890cull,	/* ftoin r0, r0                  ; fmul r1, rf36.h, rf12 */
  0x64003081f5f9994dull,	/* ftoin r1, r1                  ; fmul r2, rf37.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c0031817c8313c0ull,	/* shl r1, r1, rf15              ; nop */
  0x3c003180b6808000ull,	/* or r0, r0, r1                 ; nop */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3c00318bb6830440ull,	/* or tmud, r0, rf17             ; nop */
  0x3c003346bbf80740ull,	/* nop                           ; mov tmuau, rf29 */
  0x3de021953883e544ull,	/* add rf21, rf21, 4             ; nop */
  0x3de031833883e540ull,	/* add r3, rf21, 0               ; nop */
  0x3c002196788330c0ull,	/* min rf22, r3, rf3             ; nop */
  0x3c0031833883e156ull,	/* add r3, rf5, rf22             ; nop */
  0x3c003183fc803000ull,	/* itof r3, r3                   ; nop */
  0x3de031830583b027ull,	/* fadd r3, r3, 0x3f000000       ; nop */
  0x540030c6bbcc01c0ull,	/* nop                           ; fmul r3, r3, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbec0000ull,	/* nop                           ; mov tmut, r3 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3de031833883e541ull,	/* add r3, rf21, 1               ; nop */
  0x3c002197788330c0ull,	/* min rf23, r3, rf3             ; nop */
  0x3c0031833883e157ull,	/* add r3, rf5, rf23             ; nop */
  0x3c003183fc803000ull,	/* itof r3, r3                   ; nop */
  0x3de031830583b027ull,	/* fadd r3, r3, 0x3f000000       ; nop */
  0x540030c6bbcc01c0ull,	/* nop                           ; fmul r3, r3, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbec0000ull,	/* nop                           ; mov tmut, r3 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3de031833883e542ull,	/* add r3, rf21, 2               ; nop */
  0x3c002198788330c0ull,	/* min rf24, r3, rf3             ; nop */
  0x3c0031833883e158ull,	/* add r3, rf5, rf24             ; nop */
  0x3c003183fc803000ull,	/* itof r3, r3                   ; nop */
  0x3de031830583b027ull,	/* fadd r3, r3, 0x3f000000       ; nop */
  0x540030c6bbcc01c0ull,	/* nop                           ; fmul r3, r3, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbec0000ull,	/* nop                           ; mov tmut, r3 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3de031833883e543ull,	/* add r3, rf21, 3               ; nop */
  0x3c002199788330c0ull,	/* min rf25, r3, rf3             ; nop */
  0x3c0031833883e159ull,	/* add r3, rf5, rf25             ; nop */
  0x3c003183fc803000ull,	/* itof r3, r3                   ; nop */
  0x3de031830583b027ull,	/* fadd r3, r3, 0x3f000000       ; nop */
  0x540030c6bbcc01c0ull,	/* nop                           ; fmul r3, r3, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbec0000ull,	/* nop                           ; mov tmut, r3 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x0c003006bbf80589ull,	/* nop                           ; umul24 r0, rf22, rf9 */
  0x3c00219a38830500ull,	/* add rf26, r0, rf20            ; nop */
  0x0c003006bbf805c9ull,	/* nop                           ; umul24 r0, rf23, rf9 */
  0x3c00219b38830500ull,	/* add rf27, r0, rf20            ; nop */
  0x0c003006bbf80609ull,	/* nop                           ; umul24 r0, rf24, rf9 */
  0x3c00219c38830500ull,	/* add rf28, r0, rf20            ; nop */
  0x0c003006bbf80649ull,	/* nop                           ; umul24 r0, rf25, rf9 */
  0x3c00219d38830500ull,	/* add rf29, r0, rf20            ; nop */
  0x3c87b186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf30 */
  0x3c87f186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf31 */
  0x3c003186bb800000ull,	/* nop                           ; nop */
  0x64003006bbf8078bull,	/* nop                           ; fmul r0, rf30.l, rf11 */
  0x74003040f5f9878cull,	/* ftoin r0, r0                  ; fmul r1, rf30.h, rf12 */
  0x64003081f5f997cdull,	/* ftoin r1, r1                  ; fmul r2, rf31.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c8831817c8313c0ull,	/* shl r1, r1, rf15              ; nop                         ; ldtmu.rf32 */
  0x3c887180b6808000ull,	/* or r0, r0, r1                 ; nop                         ; ldtmu.rf33 */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3c00318bb6830440ull,	/* or tmud, r0, rf17             ; nop */
  0x3c003346bbf80680ull,	/* nop                           ; mov tmuau, rf26 */
  0x64003006bbf8080bull,	/* nop                           ; fmul r0, rf32.l, rf11 */
  0x74003040f5f9880cull,	/* ftoin r0, r0                  ; fmul r1, rf32.h, rf12 */
  0x64003081f5f9984dull,	/* ftoin r1, r1                  ; fmul r2, rf33.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c88b1817c8313c0ull,	/* shl r1, r1, rf15              ; nop                         ; ldtmu.rf34 */
  0x3c88f180b6808000ull,	/* or r0, r0, r1                 ; nop                         ; ldtmu.rf35 */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3c00318bb6830440ull,	/* or tmud, r0, rf17             ; nop */
  0x3c003346bbf806c0ull,	/* nop                           ; mov tmuau, rf27 */
  0x64003006bbf8088bull,	/* nop                           ; fmul r0, rf34.l, rf11 */
  0x74003040f5f9888cull,	/* ftoin r0, r0                  ; fmul r1, rf34.h, rf12 */
  0x64003081f5f998cdull,	/* ftoin r1, r1                  ; fmul r2, rf35.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c8931817c8313c0ull,	/* shl r1, r1, rf15              ; nop                         ; ldtmu.rf36 */
  0x3c897180b6808000ull,	/* or r0, r0, r1                 ; nop                         ; ldtmu.rf37 */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3c00318bb6830440ull,	/* or tmud, r0, rf17             ; nop */
  0x3c003346bbf80700ull,	/* nop                           ; mov tmuau, rf28 */
  0x64003006bbf8090bull,	/* nop                           ; fmul r0, rf36.l, rf11 */
  0x74003040f5f9890cull,	/* ftoin r0, r0                  ; fmul r1, rf36.h, rf12 */
  0x64003081f5f9994dull,	/* ftoin r1, r1                  ; fmul r2, rf37.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c0031817c8313c0ull,	/* shl r1, r1, rf15              ; nop */
  0x3c003180b6808000ull,	/* or r0, r0, r1                 ; nop */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3c00318bb6830440ull,	/* or tmud, r0, rf17             ; nop */
  0x3c003346bbf80740ull,	/* nop                           ; mov tmuau, rf29 */
  0x3de021953883e544ull,	/* add rf21, rf21, 4             ; nop */
  0x3de031833883e540ull,	/* add r3, rf21, 0               ; nop */
  0x3c002196788330c0ull,	/* min rf22, r3, rf3             ; nop */
  0x3c0031833883e156ull,	/* add r3, rf5, rf22             ; nop */
  0x3c003183fc803000ull,	/* itof r3, r3                   ; nop */
  0x3de031830583b027ull,	/* fadd r3, r3, 0x3f000000       ; nop */
  0x540030c6bbcc01c0ull,	/* nop                           ; fmul r3, r3, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbec0000ull,	/* nop                           ; mov tmut, r3 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3de031833883e541ull,	/* add r3, rf21, 1               ; nop */
  0x3c002197788330c0ull,	/* min rf23, r3, rf3             ; nop */
  0x3c0031833883e157ull,	/* add r3, rf5, rf23             ; nop */
  0x3c003183fc803000ull,	/* itof r3, r3                   ; nop */
  0x3de031830583b027ull,	/* fadd r3, r3, 0x3f000000       ; nop */
  0x540030c6bbcc01c0ull,	/* nop                           ; fmul r3, r3, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbec0000ull,	/* nop                           ; mov tmut, r3 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3de031833883e542ull,	/* add r3, rf21, 2               ; nop */
  0x3c002198788330c0ull,	/* min rf24, r3, rf3             ; nop */
  0x3c0031833883e158ull,	/* add r3, rf5, rf24             ; nop */
  0x3c003183fc803000ull,	/* itof r3, r3                   ; nop */
  0x3de031830583b027ull,	/* fadd r3, r3, 0x3f000000       ; nop */
  0x540030c6bbcc01c0ull,	/* nop                           ; fmul r3, r3, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbec0000ull,	/* nop                           ; mov tmut, r3 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3de031833883e543ull,	/* add r3, rf21, 3               ; nop */
  0x3c002199788330c0ull,	/* min rf25, r3, rf3             ; nop */
  0x3c0031833883e159ull,	/* add r3, rf5, rf25             ; nop */
  0x3c003183fc803000ull,	/* itof r3, r3                   ; nop */
  0x3de031830583b027ull,	/* fadd r3, r3, 0x3f000000       ; nop */
  0x540030c6bbcc01c0ull,	/* nop                           ; fmul r3, r3, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbec0000ull,	/* nop                           ; mov tmut, r3 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x0c003006bbf80589ull,	/* nop                           ; umul24 r0, rf22, rf9 */
  0x3c00219a38830500ull,	/* add rf26, r0, rf20            ; nop */
  0x0c003006bbf805c9ull,	/* nop                           ; umul24 r0, rf23, rf9 */
  0x3c00219b38830500ull,	/* add rf27, r0, rf20            ; nop */
  0x0c003006bbf80609ull,	/* nop                           ; umul24 r0, rf24, rf9 */
  0x3c00219c38830500ull,	/* add rf28, r0, rf20            ; nop */
  0x0c003006bbf80649ull,	/* nop                           ; umul24 r0, rf25, rf9 */
  0x3c00219d38830500ull,	/* add rf29, r0, rf20            ; nop */
  0x3c87b186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf30 */
  0x3c87f186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf31 */
  0x3c003186bb800000ull,	/* nop                           ; nop */
  0x64003006bbf8078bull,	/* nop                           ; fmul r0, rf30.l, rf11 */
  0x74003040f5f9878cull,	/* ftoin r0, r0                  ; fmul r1, rf30.h, rf12 */
  0x64003081f5f997cdull,	/* ftoin r1, r1                  ; fmul r2, rf31.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c8831817c8313c0ull,	/* shl r1, r1, rf15              ; nop                         ; ldtmu.rf32 */
  0x3c887180b6808000ull,	/* or r0, r0, r1                 ; nop                         ; ldtmu.rf33 */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3c00318bb6830440ull,	/* or tmud, r0, rf17             ; nop */
  0x3c003346bbf80680ull,	/* nop                           ; mov tmuau, rf26 */
  0x64003006bbf8080bull,	/* nop                           ; fmul r0, rf32.l, rf11 */
  0x74003040f5f9880cull,	/* ftoin r0, r0                  ; fmul r1, rf32.h, rf12 */
  0x64003081f5f9984dull,	/* ftoin r1, r1                  ; fmul r2, rf33.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c88b1817c8313c0ull,	/* shl r1, r1, rf15              ; nop                         ; ldtmu.rf34 */
  0x3c88f180b6808000ull,	/* or r0, r0, r1                 ; nop                         ; ldtmu.rf35 */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3c00318bb6830440ull,	/* or tmud, r0, rf17             ; nop */
  0x3c003346bbf806c0ull,	/* nop                           ; mov tmuau, rf27 */
  0x64003006bbf8088bull,	/* nop                           ; fmul r0, rf34.l, rf11 */
  0x74003040f5f9888cull,	/* ftoin r0, r0                  ; fmul r1, rf34.h, rf12 */
  0x64003081f5f998cdull,	/* ftoin r1, r1                  ; fmul r2, rf35.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c8931817c8313c0ull,	/* shl r1, r1, rf15              ; nop                         ; ldtmu.rf36 */
  0x3c897180b6808000ull,	/* or r0, r0, r1                 ; nop                         ; ldtmu.rf37 */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3c00318bb6830440ull,	/* or tmud, r0, rf17             ; nop */
  0x3c003346bbf80700ull,	/* nop                           ; mov tmuau, rf28 */
  0x64003006bbf8090bull,	/* nop                           ; fmul r0, rf36.l, rf11 */
  0x74003040f5f9890cull,	/* ftoin r0, r0                  ; fmul r1, rf36.h, rf12 */
  0x64003081f5f9994dull,	/* ftoin r1, r1                  ; fmul r2, rf37.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c0031817c8313c0ull,	/* shl r1, r1, rf15              ; nop */
  0x3c003180b6808000ull,	/* or r0, r0, r1                 ; nop */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3c00318bb6830440ull,	/* or tmud, r0, rf17             ; nop */
  0x3c003346bbf80740ull,	/* nop                           ; mov tmuau, rf29 */
  0x3de021953883e544ull,	/* add rf21, rf21, 4             ; nop */
  0x3de031833883e540ull,	/* add r3, rf21, 0               ; nop */
  0x3c002196788330c0ull,	/* min rf22, r3, rf3             ; nop */
  0x3c0031833883e156ull,	/* add r3, rf5, rf22             ; nop */
  0x3c003183fc803000ull,	/* itof r3, r3                   ; nop */
  0x3de031830583b027ull,	/* fadd r3, r3, 0x3f000000       ; nop */
  0x540030c6bbcc01c0ull,	/* nop                           ; fmul r3, r3, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbec0000ull,	/* nop                           ; mov tmut, r3 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3de031833883e541ull,	/* add r3, rf21, 1               ; nop */
  0x3c002197788330c0ull,	/* min rf23, r3, rf3             ; nop */
  0x3c0031833883e157ull,	/* add r3, rf5, rf23             ; nop */
  0x3c003183fc803000ull,	/* itof r3, r3                   ; nop */
  0x3de031830583b027ull,	/* fadd r3, r3, 0x3f000000       ; nop */
  0x540030c6bbcc01c0ull,	/* nop                           ; fmul r3, r3, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbec0000ull,	/* nop                           ; mov tmut, r3 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3de031833883e542ull,	/* add r3, rf21, 2               ; nop */
  0x3c002198788330c0ull,	/* min rf24, r3, rf3             ; nop */
  0x3c0031833883e158ull,	/* add r3, rf5, rf24             ; nop */
  0x3c003183fc803000ull,	/* itof r3, r3                   ; nop */
  0x3de031830583b027ull,	/* fadd r3, r3, 0x3f000000       ; nop */
  0x540030c6bbcc01c0ull,	/* nop                           ; fmul r3, r3, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbec0000ull,	/* nop                           ; mov tmut, r3 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3de031833883e543ull,	/* add r3, rf21, 3               ; nop */
  0x3c002199788330c0ull,	/* min rf25, r3, rf3             ; nop */
  0x3c0031833883e159ull,	/* add r3, rf5, rf25             ; nop */
  0x3c003183fc803000ull,	/* itof r3, r3                   ; nop */
  0x3de031830583b027ull,	/* fadd r3, r3, 0x3f000000       ; nop */
  0x540030c6bbcc01c0ull,	/* nop                           ; fmul r3, r3, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbec0000ull,	/* nop                           ; mov tmut, r3 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x0c003006bbf80589ull,	/* nop                           ; umul24 r0, rf22, rf9 */
  0x3c00219a38830500ull,	/* add rf26, r0, rf20            ; nop */
  0x0c003006bbf805c9ull,	/* nop                           ; umul24 r0, rf23, rf9 */
  0x3c00219b38830500ull,	/* add rf27, r0, rf20            ; nop */
  0x0c003006bbf80609ull,	/* nop                           ; umul24 r0, rf24, rf9 */
  0x3c00219c38830500ull,	/* add rf28, r0, rf20            ; nop */
  0x0c003006bbf80649ull,	/* nop                           ; umul24 r0, rf25, rf9 */
  0x3c00219d38830500ull,	/* add rf29, r0, rf20            ; nop */
  0x3c87b186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf30 */
  0x3c87f186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf31 */
  0x3c003186bb800000ull,	/* nop                           ; nop */
  0x64003006bbf8078bull,	/* nop                           ; fmul r0, rf30.l, rf11 */
  0x74003040f5f9878cull,	/* ftoin r0, r0                  ; fmul r1, rf30.h, rf12 */
  0x64003081f5f997cdull,	/* ftoin r1, r1                  ; fmul r2, rf31.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c8831817c8313c0ull,	/* shl r1, r1, rf15              ; nop                         ; ldtmu.rf32 */
  0x3c887180b6808000ull,	/* or r0, r0, r1                 ; nop                         ; ldtmu.rf33 */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3c00318bb6830440ull,	/* or tmud, r0, rf17             ; nop */
  0x3c003346bbf80680ull,	/* nop                           ; mov tmuau, rf26 */
  0x64003006bbf8080bull,	/* nop                           ; fmul r0, rf32.l, rf11 */
  0x74003040f5f9880cull,	/* ftoin r0, r0                  ; fmul r1, rf32.h, rf12 */
  0x64003081f5f9984dull,	/* ftoin r1, r1                  ; fmul r2, rf33.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c88b1817c8313c0ull,	/* shl r1, r1, rf15              ; nop                         ; ldtmu.rf34 */
  0x3c88f180b6808000ull,	/* or r0, r0, r1                 ; nop                         ; ldtmu.rf35 */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3c00318bb6830440ull,	/* or tmud, r0, rf17             ; nop */
  0x3c003346bbf806c0ull,	/* nop                           ; mov tmuau, rf27 */
  0x64003006bbf8088bull,	/* nop                           ; fmul r0, rf34.l, rf11 */
  0x74003040f5f9888cull,	/* ftoin r0, r0                  ; fmul r1, rf34.h, rf12 */
  0x64003081f5f998cdull,	/* ftoin r1, r1                  ; fmul r2, rf35.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c8931817c8313c0ull,	/* shl r1, r1, rf15              ; nop                         ; ldtmu.rf36 */
  0x3c897180b6808000ull,	/* or r0, r0, r1                 ; nop                         ; ldtmu.rf37 */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3c00318bb6830440ull,	/* or tmud, r0, rf17             ; nop */
  0x3c003346bbf80700ull,	/* nop                           ; mov tmuau, rf28 */
  0x64003006bbf8090bull,	/* nop                           ; fmul r0, rf36.l, rf11 */
  0x74003040f5f9890cull,	/* ftoin r0, r0                  ; fmul r1, rf36.h, rf12 */
  0x64003081f5f9994dull,	/* ftoin r1, r1                  ; fmul r2, rf37.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c0031817c8313c0ull,	/* shl r1, r1, rf15              ; nop */
  0x3c003180b6808000ull,	/* or r0, r0, r1                 ; nop */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3c00318bb6830440ull,	/* or tmud, r0, rf17             ; nop */
  0x3c003346bbf80740ull,	/* nop                           ; mov tmuau, rf29 */
  0x3c003186bb815000ull,	/* tmuwt -                       ; nop */
  0x3c203186bb800000ull,	/* nop                           ; nop                         ; thrsw */
  0x3c003186bb800000ull,	/* nop                           ; nop */
  0x3c003186bb800000ull,	/* nop                           ; nop */
};
static const uint64_t scale_nolookup16[] = {
  0x3d807186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf1 */
  0x3d80f186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf3 */
  0x3d813186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf4 */
  0x3d817186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf5 */
  0x3d81b186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf6 */
  0x3d81f186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf7 */
  0x3d823186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf8 */
  0x3d827186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf9 */
  0x3d82b186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf10 */
  0x3d82f186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf11 */
  0x3d833186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf12 */
  0x3d837186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf13 */
  0x3d83b186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf14 */
  0x3d83f186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf15 */
  0x3d843186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf16 */
  0x3d847186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf17 */
  0x3c003186bb800000ull,	/* nop                           ; nop */
  0x3de031807c83e010ull,	/* shl r0, rf0, -16              ; nop */
  0x3de031807d83800cull,	/* shr r0, r0, 12                ; nop */
  0x3c003181bb802000ull,	/* eidx r1                       ; nop */
  0x3c00318038808000ull,	/* add r0, r0, r1                ; nop */
  0x3c00318078830040ull,	/* min r0, r0, rf1               ; nop */
  0x3de031817d83e010ull,	/* shr r1, rf0, -16              ; nop */
  0x3c00148238e06100ull,	/* add r2, rf4, r0               ; mov rf18, r0 */
  0x3c003182fc802000ull,	/* itof r2, r2                   ; nop */
  0x3de031820583a027ull,	/* fadd r2, r2, 0x3f000000       ; nop */
  0x540014c6bbc80180ull,	/* nop                           ; fmul rf19, r2, rf6 */
  0x3c0031807c83e48aull,	/* shl r0, rf18, rf10            ; nop */
  0x3c00219438830200ull,	/* add rf20, r0, rf8             ; nop */
  0x3de021957c839004ull,	/* shl rf21, r1, 4               ; nop */
  0x3de031833883e540ull,	/* add r3, rf21, 0               ; nop */
  0x3c002196788330c0ull,	/* min rf22, r3, rf3             ; nop */
  0x3de031833883e541ull,	/* add r3, rf21, 1               ; nop */
  0x3c002197788330c0ull,	/* min rf23, r3, rf3             ; nop */
  0x3de031833883e542ull,	/* add r3, rf21, 2               ; nop */
  0x3c002198788330c0ull,	/* min rf24, r3, rf3             ; nop */
  0x3de031833883e543ull,	/* add r3, rf21, 3               ; nop */
  0x3c002199788330c0ull,	/* min rf25, r3, rf3             ; nop */
  0x0c003006bbf80589ull,	/* nop                           ; umul24 r0, rf22, rf9 */
  0x3c00219a38830500ull,	/* add rf26, r0, rf20            ; nop */
  0x0c003006bbf805c9ull,	/* nop                           ; umul24 r0, rf23, rf9 */
  0x3c00219b38830500ull,	/* add rf27, r0, rf20            ; nop */
  0x0c003006bbf80609ull,	/* nop                           ; umul24 r0, rf24, rf9 */
  0x3c00219c38830500ull,	/* add rf28, r0, rf20            ; nop */
  0x0c003006bbf80649ull,	/* nop                           ; umul24 r0, rf25, rf9 */
  0x3c00219d38830500ull,	/* add rf29, r0, rf20            ; nop */
  0x3c00318bb6836440ull,	/* or tmud, rf17, rf17           ; nop */
  0x3c003346bbf80680ull,	/* nop                           ; mov tmuau, rf26 */
  0x3c00318bb6836440ull,	/* or tmud, rf17, rf17           ; nop */
  0x3c003346bbf806c0ull,	/* nop                           ; mov tmuau, rf27 */
  0x3c00318bb6836440ull,	/* or tmud, rf17, rf17           ; nop */
  0x3c003346bbf80700ull,	/* nop                           ; mov tmuau, rf28 */
  0x3c00318bb6836440ull,	/* or tmud, rf17, rf17           ; nop */
  0x3c003346bbf80740ull,	/* nop                           ; mov tmuau, rf29 */
  0x3de021953883e544ull,	/* add rf21, rf21, 4             ; nop */
  0x3de031833883e540ull,	/* add r3, rf21, 0               ; nop */
  0x3c002196788330c0ull,	/* min rf22, r3, rf3             ; nop */
  0x3de031833883e541ull,	/* add r3, rf21, 1               ; nop */
  0x3c002197788330c0ull,	/* min rf23, r3, rf3             ; nop */
  0x3de031833883e542ull,	/* add r3, rf21, 2               ; nop */
  0x3c002198788330c0ull,	/* min rf24, r3, rf3             ; nop */
  0x3de031833883e543ull,	/* add r3, rf21, 3               ; nop */
  0x3c002199788330c0ull,	/* min rf25, r3, rf3             ; nop */
  0x0c003006bbf80589ull,	/* nop                           ; umul24 r0, rf22, rf9 */
  0x3c00219a38830500ull,	/* add rf26, r0, rf20            ; nop */
  0x0c003006bbf805c9ull,	/* nop                           ; umul24 r0, rf23, rf9 */
  0x3c00219b38830500ull,	/* add rf27, r0, rf20            ; nop */
  0x0c003006bbf80609ull,	/* nop                           ; umul24 r0, rf24, rf9 */
  0x3c00219c38830500ull,	/* add rf28, r0, rf20            ; nop */
  0x0c003006bbf80649ull,	/* nop                           ; umul24 r0, rf25, rf9 */
  0x3c00219d38830500ull,	/* add rf29, r0, rf20            ; nop */
  0x3c00318bb6836440ull,	/* or tmud, rf17, rf17           ; nop */
  0x3c003346bbf80680ull,	/* nop                           ; mov tmuau, rf26 */
  0x3c00318bb6836440ull,	/* or tmud, rf17, rf17           ; nop */
  0x3c003346bbf806c0ull,	/* nop                           ; mov tmuau, rf27 */
  0x3c00318bb6836440ull,	/* or tmud, rf17, rf17           ; nop */
  0x3c003346bbf80700ull,	/* nop                           ; mov tmuau, rf28 */
  0x3c00318bb6836440ull,	/* or tmud, rf17, rf17           ; nop */
  0x3c003346bbf80740ull,	/* nop                           ; mov tmuau, rf29 */
  0x3de021953883e544ull,	/* add rf21, rf21, 4             ; nop */
  0x3de031833883e540ull,	/* add r3, rf21, 0               ; nop */
  0x3c002196788330c0ull,	/* min rf22, r3, rf3             ; nop */
  0x3de031833883e541ull,	/* add r3, rf21, 1               ; nop */
  0x3c002197788330c0ull,	/* min rf23, r3, rf3             ; nop */
  0x3de031833883e542ull,	/* add r3, rf21, 2               ; nop */
  0x3c002198788330c0ull,	/* min rf24, r3, rf3             ; nop */
  0x3de031833883e543ull,	/* add r3, rf21, 3               ; nop */
  0x3c002199788330c0ull,	/* min rf25, r3, rf3             ; nop */
  0x0c003006bbf80589ull,	/* nop                           ; umul24 r0, rf22, rf9 */
  0x3c00219a38830500ull,	/* add rf26, r0, rf20            ; nop */
  0x0c003006bbf805c9ull,	/* nop                           ; umul24 r0, rf23, rf9 */
  0x3c00219b38830500ull,	/* add rf27, r0, rf20            ; nop */
  0x0c003006bbf80609ull,	/* nop                           ; umul24 r0, rf24, rf9 */
  0x3c00219c38830500ull,	/* add rf28, r0, rf20            ; nop */
  0x0c003006bbf80649ull,	/* nop                           ; umul24 r0, rf25, rf9 */
  0x3c00219d38830500ull,	/* add rf29, r0, rf20            ; nop */
  0x3c00318bb6836440ull,	/* or tmud, rf17, rf17           ; nop */
  0x3c003346bbf80680ull,	/* nop                           ; mov tmuau, rf26 */
  0x3c00318bb6836440ull,	/* or tmud, rf17, rf17           ; nop */
  0x3c003346bbf806c0ull,	/* nop                           ; mov tmuau, rf27 */
  0x3c00318bb6836440ull,	/* or tmud, rf17, rf17           ; nop */
  0x3c003346bbf80700ull,	/* nop                           ; mov tmuau, rf28 */
  0x3c00318bb6836440ull,	/* or tmud, rf17, rf17           ; nop */
  0x3c003346bbf80740ull,	/* nop                           ; mov tmuau, rf29 */
  0x3de021953883e544ull,	/* add rf21, rf21, 4             ; nop */
  0x3de031833883e540ull,	/* add r3, rf21, 0               ; nop */
  0x3c002196788330c0ull,	/* min rf22, r3, rf3             ; nop */
  0x3de031833883e541ull,	/* add r3, rf21, 1               ; nop */
  0x3c002197788330c0ull,	/* min rf23, r3, rf3             ; nop */
  0x3de031833883e542ull,	/* add r3, rf21, 2               ; nop */
  0x3c002198788330c0ull,	/* min rf24, r3, rf3             ; nop */
  0x3de031833883e543ull,	/* add r3, rf21, 3               ; nop */
  0x3c002199788330c0ull,	/* min rf25, r3, rf3             ; nop */
  0x0c003006bbf80589ull,	/* nop                           ; umul24 r0, rf22, rf9 */
  0x3c00219a38830500ull,	/* add rf26, r0, rf20            ; nop */
  0x0c003006bbf805c9ull,	/* nop                           ; umul24 r0, rf23, rf9 */
  0x3c00219b38830500ull,	/* add rf27, r0, rf20            ; nop */
  0x0c003006bbf80609ull,	/* nop                           ; umul24 r0, rf24, rf9 */
  0x3c00219c38830500ull,	/* add rf28, r0, rf20            ; nop */
  0x0c003006bbf80649ull,	/* nop                           ; umul24 r0, rf25, rf9 */
  0x3c00219d38830500ull,	/* add rf29, r0, rf20            ; nop */
  0x3c00318bb6836440ull,	/* or tmud, rf17, rf17           ; nop */
  0x3c003346bbf80680ull,	/* nop                           ; mov tmuau, rf26 */
  0x3c00318bb6836440ull,	/* or tmud, rf17, rf17           ; nop */
  0x3c003346bbf806c0ull,	/* nop                           ; mov tmuau, rf27 */
  0x3c00318bb6836440ull,	/* or tmud, rf17, rf17           ; nop */
  0x3c003346bbf80700ull,	/* nop                           ; mov tmuau, rf28 */
  0x3c00318bb6836440ull,	/* or tmud, rf17, rf17           ; nop */
  0x3c003346bbf80740ull,	/* nop                           ; mov tmuau, rf29 */
  0x3c003186bb815000ull,	/* tmuwt -                       ; nop */
  0x3c203186bb800000ull,	/* nop                           ; nop                         ; thrsw */
  0x3c003186bb800000ull,	/* nop                           ; nop */
  0x3c003186bb800000ull,	/* nop                           ; nop */
};
static const uint64_t scale_nowrite16[] = {
  0x3d807186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf1 */
  0x3d80f186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf3 */
  0x3d813186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf4 */
  0x3d817186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf5 */
  0x3d81b186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf6 */
  0x3d81f186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf7 */
  0x3d823186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf8 */
  0x3d827186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf9 */
  0x3d82b186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf10 */
  0x3d82f186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf11 */
  0x3d833186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf12 */
  0x3d837186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf13 */
  0x3d83b186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf14 */
  0x3d83f186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf15 */
  0x3d843186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf16 */
  0x3d847186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf17 */
  0x3c003186bb800000ull,	/* nop                           ; nop */
  0x3de031807c83e010ull,	/* shl r0, rf0, -16              ; nop */
  0x3de031807d83800cull,	/* shr r0, r0, 12                ; nop */
  0x3c003181bb802000ull,	/* eidx r1                       ; nop */
  0x3c00318038808000ull,	/* add r0, r0, r1                ; nop */
  0x3c00318078830040ull,	/* min r0, r0, rf1               ; nop */
  0x3de031817d83e010ull,	/* shr r1, rf0, -16              ; nop */
  0x3c00148238e06100ull,	/* add r2, rf4, r0               ; mov rf18, r0 */
  0x3c003182fc802000ull,	/* itof r2, r2                   ; nop */
  0x3de031820583a027ull,	/* fadd r2, r2, 0x3f000000       ; nop */
  0x540014c6bbc80180ull,	/* nop                           ; fmul rf19, r2, rf6 */
  0x3c0031807c83e48aull,	/* shl r0, rf18, rf10            ; nop */
  0x3c00219438830200ull,	/* add rf20, r0, rf8             ; nop */
  0x3de021957c839004ull,	/* shl rf21, r1, 4               ; nop */
  0x3de031833883e540ull,	/* add r3, rf21, 0               ; nop */
  0x3c002196788330c0ull,	/* min rf22, r3, rf3             ; nop */
  0x3c0031833883e156ull,	/* add r3, rf5, rf22             ; nop */
  0x3c003183fc803000ull,	/* itof r3, r3                   ; nop */
  0x3de031830583b027ull,	/* fadd r3, r3, 0x3f000000       ; nop */
  0x540030c6bbcc01c0ull,	/* nop                           ; fmul r3, r3, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbec0000ull,	/* nop                           ; mov tmut, r3 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3de031833883e541ull,	/* add r3, rf21, 1               ; nop */
  0x3c002197788330c0ull,	/* min rf23, r3, rf3             ; nop */
  0x3c0031833883e157ull,	/* add r3, rf5, rf23             ; nop */
  0x3c003183fc803000ull,	/* itof r3, r3                   ; nop */
  0x3de031830583b027ull,	/* fadd r3, r3, 0x3f000000       ; nop */
  0x540030c6bbcc01c0ull,	/* nop                           ; fmul r3, r3, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbec0000ull,	/* nop                           ; mov tmut, r3 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3de031833883e542ull,	/* add r3, rf21, 2               ; nop */
  0x3c002198788330c0ull,	/* min rf24, r3, rf3             ; nop */
  0x3c0031833883e158ull,	/* add r3, rf5, rf24             ; nop */
  0x3c003183fc803000ull,	/* itof r3, r3                   ; nop */
  0x3de031830583b027ull,	/* fadd r3, r3, 0x3f000000       ; nop */
  0x540030c6bbcc01c0ull,	/* nop                           ; fmul r3, r3, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbec0000ull,	/* nop                           ; mov tmut, r3 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3de031833883e543ull,	/* add r3, rf21, 3               ; nop */
  0x3c002199788330c0ull,	/* min rf25, r3, rf3             ; nop */
  0x3c0031833883e159ull,	/* add r3, rf5, rf25             ; nop */
  0x3c003183fc803000ull,	/* itof r3, r3                   ; nop */
  0x3de031830583b027ull,	/* fadd r3, r3, 0x3f000000       ; nop */
  0x540030c6bbcc01c0ull,	/* nop                           ; fmul r3, r3, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbec0000ull,	/* nop                           ; mov tmut, r3 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x0c003006bbf80589ull,	/* nop                           ; umul24 r0, rf22, rf9 */
  0x3c00219a38830500ull,	/* add rf26, r0, rf20            ; nop */
  0x0c003006bbf805c9ull,	/* nop                           ; umul24 r0, rf23, rf9 */
  0x3c00219b38830500ull,	/* add rf27, r0, rf20            ; nop */
  0x0c003006bbf80609ull,	/* nop                           ; umul24 r0, rf24, rf9 */
  0x3c00219c38830500ull,	/* add rf28, r0, rf20            ; nop */
  0x0c003006bbf80649ull,	/* nop                           ; umul24 r0, rf25, rf9 */
  0x3c00219d38830500ull,	/* add rf29, r0, rf20            ; nop */
  0x3c87b186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf30 */
  0x3c87f186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf31 */
  0x3c003186bb800000ull,	/* nop                           ; nop */
  0x64003006bbf8078bull,	/* nop                           ; fmul r0, rf30.l, rf11 */
  0x74003040f5f9878cull,	/* ftoin r0, r0                  ; fmul r1, rf30.h, rf12 */
  0x64003081f5f997cdull,	/* ftoin r1, r1                  ; fmul r2, rf31.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c8831817c8313c0ull,	/* shl r1, r1, rf15              ; nop                         ; ldtmu.rf32 */
  0x3c887180b6808000ull,	/* or r0, r0, r1                 ; nop                         ; ldtmu.rf33 */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3d84b186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf18 */
  0x64003006bbf8080bull,	/* nop                           ; fmul r0, rf32.l, rf11 */
  0x74003040f5f9880cull,	/* ftoin r0, r0                  ; fmul r1, rf32.h, rf12 */
  0x64003081f5f9984dull,	/* ftoin r1, r1                  ; fmul r2, rf33.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c88b1817c8313c0ull,	/* shl r1, r1, rf15              ; nop                         ; ldtmu.rf34 */
  0x3c88f180b6808000ull,	/* or r0, r0, r1                 ; nop                         ; ldtmu.rf35 */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3d84b186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf18 */
  0x64003006bbf8088bull,	/* nop                           ; fmul r0, rf34.l, rf11 */
  0x74003040f5f9888cull,	/* ftoin r0, r0                  ; fmul r1, rf34.h, rf12 */
  0x64003081f5f998cdull,	/* ftoin r1, r1                  ; fmul r2, rf35.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c8931817c8313c0ull,	/* shl r1, r1, rf15              ; nop                         ; ldtmu.rf36 */
  0x3c897180b6808000ull,	/* or r0, r0, r1                 ; nop                         ; ldtmu.rf37 */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3d84b186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf18 */
  0x64003006bbf8090bull,	/* nop                           ; fmul r0, rf36.l, rf11 */
  0x74003040f5f9890cull,	/* ftoin r0, r0                  ; fmul r1, rf36.h, rf12 */
  0x64003081f5f9994dull,	/* ftoin r1, r1                  ; fmul r2, rf37.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c0031817c8313c0ull,	/* shl r1, r1, rf15              ; nop */
  0x3c003180b6808000ull,	/* or r0, r0, r1                 ; nop */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3d84b186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf18 */
  0x3de021953883e544ull,	/* add rf21, rf21, 4             ; nop */
  0x3de031833883e540ull,	/* add r3, rf21, 0               ; nop */
  0x3c002196788330c0ull,	/* min rf22, r3, rf3             ; nop */
  0x3c0031833883e156ull,	/* add r3, rf5, rf22             ; nop */
  0x3c003183fc803000ull,	/* itof r3, r3                   ; nop */
  0x3de031830583b027ull,	/* fadd r3, r3, 0x3f000000       ; nop */
  0x540030c6bbcc01c0ull,	/* nop                           ; fmul r3, r3, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbec0000ull,	/* nop                           ; mov tmut, r3 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3de031833883e541ull,	/* add r3, rf21, 1               ; nop */
  0x3c002197788330c0ull,	/* min rf23, r3, rf3             ; nop */
  0x3c0031833883e157ull,	/* add r3, rf5, rf23             ; nop */
  0x3c003183fc803000ull,	/* itof r3, r3                   ; nop */
  0x3de031830583b027ull,	/* fadd r3, r3, 0x3f000000       ; nop */
  0x540030c6bbcc01c0ull,	/* nop                           ; fmul r3, r3, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbec0000ull,	/* nop                           ; mov tmut, r3 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3de031833883e542ull,	/* add r3, rf21, 2               ; nop */
  0x3c002198788330c0ull,	/* min rf24, r3, rf3             ; nop */
  0x3c0031833883e158ull,	/* add r3, rf5, rf24             ; nop */
  0x3c003183fc803000ull,	/* itof r3, r3                   ; nop */
  0x3de031830583b027ull,	/* fadd r3, r3, 0x3f000000       ; nop */
  0x540030c6bbcc01c0ull,	/* nop                           ; fmul r3, r3, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbec0000ull,	/* nop                           ; mov tmut, r3 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3de031833883e543ull,	/* add r3, rf21, 3               ; nop */
  0x3c002199788330c0ull,	/* min rf25, r3, rf3             ; nop */
  0x3c0031833883e159ull,	/* add r3, rf5, rf25             ; nop */
  0x3c003183fc803000ull,	/* itof r3, r3                   ; nop */
  0x3de031830583b027ull,	/* fadd r3, r3, 0x3f000000       ; nop */
  0x540030c6bbcc01c0ull,	/* nop                           ; fmul r3, r3, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbec0000ull,	/* nop                           ; mov tmut, r3 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x0c003006bbf80589ull,	/* nop                           ; umul24 r0, rf22, rf9 */
  0x3c00219a38830500ull,	/* add rf26, r0, rf20            ; nop */
  0x0c003006bbf805c9ull,	/* nop                           ; umul24 r0, rf23, rf9 */
  0x3c00219b38830500ull,	/* add rf27, r0, rf20            ; nop */
  0x0c003006bbf80609ull,	/* nop                           ; umul24 r0, rf24, rf9 */
  0x3c00219c38830500ull,	/* add rf28, r0, rf20            ; nop */
  0x0c003006bbf80649ull,	/* nop                           ; umul24 r0, rf25, rf9 */
  0x3c00219d38830500ull,	/* add rf29, r0, rf20            ; nop */
  0x3c87b186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf30 */
  0x3c87f186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf31 */
  0x3c003186bb800000ull,	/* nop                           ; nop */
  0x64003006bbf8078bull,	/* nop                           ; fmul r0, rf30.l, rf11 */
  0x74003040f5f9878cull,	/* ftoin r0, r0                  ; fmul r1, rf30.h, rf12 */
  0x64003081f5f997cdull,	/* ftoin r1, r1                  ; fmul r2, rf31.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c8831817c8313c0ull,	/* shl r1, r1, rf15              ; nop                         ; ldtmu.rf32 */
  0x3c887180b6808000ull,	/* or r0, r0, r1                 ; nop                         ; ldtmu.rf33 */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3d84b186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf18 */
  0x64003006bbf8080bull,	/* nop                           ; fmul r0, rf32.l, rf11 */
  0x74003040f5f9880cull,	/* ftoin r0, r0                  ; fmul r1, rf32.h, rf12 */
  0x64003081f5f9984dull,	/* ftoin r1, r1                  ; fmul r2, rf33.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c88b1817c8313c0ull,	/* shl r1, r1, rf15              ; nop                         ; ldtmu.rf34 */
  0x3c88f180b6808000ull,	/* or r0, r0, r1                 ; nop                         ; ldtmu.rf35 */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3d84b186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf18 */
  0x64003006bbf8088bull,	/* nop                           ; fmul r0, rf34.l, rf11 */
  0x74003040f5f9888cull,	/* ftoin r0, r0                  ; fmul r1, rf34.h, rf12 */
  0x64003081f5f998cdull,	/* ftoin r1, r1                  ; fmul r2, rf35.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c8931817c8313c0ull,	/* shl r1, r1, rf15              ; nop                         ; ldtmu.rf36 */
  0x3c897180b6808000ull,	/* or r0, r0, r1                 ; nop                         ; ldtmu.rf37 */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3d84b186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf18 */
  0x64003006bbf8090bull,	/* nop                           ; fmul r0, rf36.l, rf11 */
  0x74003040f5f9890cull,	/* ftoin r0, r0                  ; fmul r1, rf36.h, rf12 */
  0x64003081f5f9994dull,	/* ftoin r1, r1                  ; fmul r2, rf37.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c0031817c8313c0ull,	/* shl r1, r1, rf15              ; nop */
  0x3c003180b6808000ull,	/* or r0, r0, r1                 ; nop */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3d84b186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf18 */
  0x3de021953883e544ull,	/* add rf21, rf21, 4             ; nop */
  0x3de031833883e540ull,	/* add r3, rf21, 0               ; nop */
  0x3c002196788330c0ull,	/* min rf22, r3, rf3             ; nop */
  0x3c0031833883e156ull,	/* add r3, rf5, rf22             ; nop */
  0x3c003183fc803000ull,	/* itof r3, r3                   ; nop */
  0x3de031830583b027ull,	/* fadd r3, r3, 0x3f000000       ; nop */
  0x540030c6bbcc01c0ull,	/* nop                           ; fmul r3, r3, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbec0000ull,	/* nop                           ; mov tmut, r3 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3de031833883e541ull,	/* add r3, rf21, 1               ; nop */
  0x3c002197788330c0ull,	/* min rf23, r3, rf3             ; nop */
  0x3c0031833883e157ull,	/* add r3, rf5, rf23             ; nop */
  0x3c003183fc803000ull,	/* itof r3, r3                   ; nop */
  0x3de031830583b027ull,	/* fadd r3, r3, 0x3f000000       ; nop */
  0x540030c6bbcc01c0ull,	/* nop                           ; fmul r3, r3, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbec0000ull,	/* nop                           ; mov tmut, r3 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3de031833883e542ull,	/* add r3, rf21, 2               ; nop */
  0x3c002198788330c0ull,	/* min rf24, r3, rf3             ; nop */
  0x3c0031833883e158ull,	/* add r3, rf5, rf24             ; nop */
  0x3c003183fc803000ull,	/* itof r3, r3                   ; nop */
  0x3de031830583b027ull,	/* fadd r3, r3, 0x3f000000       ; nop */
  0x540030c6bbcc01c0ull,	/* nop                           ; fmul r3, r3, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbec0000ull,	/* nop                           ; mov tmut, r3 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3de031833883e543ull,	/* add r3, rf21, 3               ; nop */
  0x3c002199788330c0ull,	/* min rf25, r3, rf3             ; nop */
  0x3c0031833883e159ull,	/* add r3, rf5, rf25             ; nop */
  0x3c003183fc803000ull,	/* itof r3, r3                   ; nop */
  0x3de031830583b027ull,	/* fadd r3, r3, 0x3f000000       ; nop */
  0x540030c6bbcc01c0ull,	/* nop                           ; fmul r3, r3, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbec0000ull,	/* nop                           ; mov tmut, r3 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x0c003006bbf80589ull,	/* nop                           ; umul24 r0, rf22, rf9 */
  0x3c00219a38830500ull,	/* add rf26, r0, rf20            ; nop */
  0x0c003006bbf805c9ull,	/* nop                           ; umul24 r0, rf23, rf9 */
  0x3c00219b38830500ull,	/* add rf27, r0, rf20            ; nop */
  0x0c003006bbf80609ull,	/* nop                           ; umul24 r0, rf24, rf9 */
  0x3c00219c38830500ull,	/* add rf28, r0, rf20            ; nop */
  0x0c003006bbf80649ull,	/* nop                           ; umul24 r0, rf25, rf9 */
  0x3c00219d38830500ull,	/* add rf29, r0, rf20            ; nop */
  0x3c87b186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf30 */
  0x3c87f186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf31 */
  0x3c003186bb800000ull,	/* nop                           ; nop */
  0x64003006bbf8078bull,	/* nop                           ; fmul r0, rf30.l, rf11 */
  0x74003040f5f9878cull,	/* ftoin r0, r0                  ; fmul r1, rf30.h, rf12 */
  0x64003081f5f997cdull,	/* ftoin r1, r1                  ; fmul r2, rf31.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c8831817c8313c0ull,	/* shl r1, r1, rf15              ; nop                         ; ldtmu.rf32 */
  0x3c887180b6808000ull,	/* or r0, r0, r1                 ; nop                         ; ldtmu.rf33 */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3d84b186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf18 */
  0x64003006bbf8080bull,	/* nop                           ; fmul r0, rf32.l, rf11 */
  0x74003040f5f9880cull,	/* ftoin r0, r0                  ; fmul r1, rf32.h, rf12 */
  0x64003081f5f9984dull,	/* ftoin r1, r1                  ; fmul r2, rf33.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c88b1817c8313c0ull,	/* shl r1, r1, rf15              ; nop                         ; ldtmu.rf34 */
  0x3c88f180b6808000ull,	/* or r0, r0, r1                 ; nop                         ; ldtmu.rf35 */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3d84b186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf18 */
  0x64003006bbf8088bull,	/* nop                           ; fmul r0, rf34.l, rf11 */
  0x74003040f5f9888cull,	/* ftoin r0, r0                  ; fmul r1, rf34.h, rf12 */
  0x64003081f5f998cdull,	/* ftoin r1, r1                  ; fmul r2, rf35.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c8931817c8313c0ull,	/* shl r1, r1, rf15              ; nop                         ; ldtmu.rf36 */
  0x3c897180b6808000ull,	/* or r0, r0, r1                 ; nop                         ; ldtmu.rf37 */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3d84b186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf18 */
  0x64003006bbf8090bull,	/* nop                           ; fmul r0, rf36.l, rf11 */
  0x74003040f5f9890cull,	/* ftoin r0, r0                  ; fmul r1, rf36.h, rf12 */
  0x64003081f5f9994dull,	/* ftoin r1, r1                  ; fmul r2, rf37.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c0031817c8313c0ull,	/* shl r1, r1, rf15              ; nop */
  0x3c003180b6808000ull,	/* or r0, r0, r1                 ; nop */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3d84b186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf18 */
  0x3de021953883e544ull,	/* add rf21, rf21, 4             ; nop */
  0x3de031833883e540ull,	/* add r3, rf21, 0               ; nop */
  0x3c002196788330c0ull,	/* min rf22, r3, rf3             ; nop */
  0x3c0031833883e156ull,	/* add r3, rf5, rf22             ; nop */
  0x3c003183fc803000ull,	/* itof r3, r3                   ; nop */
  0x3de031830583b027ull,	/* fadd r3, r3, 0x3f000000       ; nop */
  0x540030c6bbcc01c0ull,	/* nop                           ; fmul r3, r3, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbec0000ull,	/* nop                           ; mov tmut, r3 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3de031833883e541ull,	/* add r3, rf21, 1               ; nop */
  0x3c002197788330c0ull,	/* min rf23, r3, rf3             ; nop */
  0x3c0031833883e157ull,	/* add r3, rf5, rf23             ; nop */
  0x3c003183fc803000ull,	/* itof r3, r3                   ; nop */
  0x3de031830583b027ull,	/* fadd r3, r3, 0x3f000000       ; nop */
  0x540030c6bbcc01c0ull,	/* nop                           ; fmul r3, r3, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbec0000ull,	/* nop                           ; mov tmut, r3 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3de031833883e542ull,	/* add r3, rf21, 2               ; nop */
  0x3c002198788330c0ull,	/* min rf24, r3, rf3             ; nop */
  0x3c0031833883e158ull,	/* add r3, rf5, rf24             ; nop */
  0x3c003183fc803000ull,	/* itof r3, r3                   ; nop */
  0x3de031830583b027ull,	/* fadd r3, r3, 0x3f000000       ; nop */
  0x540030c6bbcc01c0ull,	/* nop                           ; fmul r3, r3, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbec0000ull,	/* nop                           ; mov tmut, r3 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3de031833883e543ull,	/* add r3, rf21, 3               ; nop */
  0x3c002199788330c0ull,	/* min rf25, r3, rf3             ; nop */
  0x3c0031833883e159ull,	/* add r3, rf5, rf25             ; nop */
  0x3c003183fc803000ull,	/* itof r3, r3                   ; nop */
  0x3de031830583b027ull,	/* fadd r3, r3, 0x3f000000       ; nop */
  0x540030c6bbcc01c0ull,	/* nop                           ; fmul r3, r3, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbec0000ull,	/* nop                           ; mov tmut, r3 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x0c003006bbf80589ull,	/* nop                           ; umul24 r0, rf22, rf9 */
  0x3c00219a38830500ull,	/* add rf26, r0, rf20            ; nop */
  0x0c003006bbf805c9ull,	/* nop                           ; umul24 r0, rf23, rf9 */
  0x3c00219b38830500ull,	/* add rf27, r0, rf20            ; nop */
  0x0c003006bbf80609ull,	/* nop                           ; umul24 r0, rf24, rf9 */
  0x3c00219c38830500ull,	/* add rf28, r0, rf20            ; nop */
  0x0c003006bbf80649ull,	/* nop                           ; umul24 r0, rf25, rf9 */
  0x3c00219d38830500ull,	/* add rf29, r0, rf20            ; nop */
  0x3c87b186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf30 */
  0x3c87f186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf31 */
  0x3c003186bb800000ull,	/* nop                           ; nop */
  0x64003006bbf8078bull,	/* nop                           ; fmul r0, rf30.l, rf11 */
  0x74003040f5f9878cull,	/* ftoin r0, r0                  ; fmul r1, rf30.h, rf12 */
  0x64003081f5f997cdull,	/* ftoin r1, r1                  ; fmul r2, rf31.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c8831817c8313c0ull,	/* shl r1, r1, rf15              ; nop                         ; ldtmu.rf32 */
  0x3c887180b6808000ull,	/* or r0, r0, r1                 ; nop                         ; ldtmu.rf33 */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3d84b186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf18 */
  0x64003006bbf8080bull,	/* nop                           ; fmul r0, rf32.l, rf11 */
  0x74003040f5f9880cull,	/* ftoin r0, r0                  ; fmul r1, rf32.h, rf12 */
  0x64003081f5f9984dull,	/* ftoin r1, r1                  ; fmul r2, rf33.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c88b1817c8313c0ull,	/* shl r1, r1, rf15              ; nop                         ; ldtmu.rf34 */
  0x3c88f180b6808000ull,	/* or r0, r0, r1                 ; nop                         ; ldtmu.rf35 */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3d84b186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf18 */
  0x64003006bbf8088bull,	/* nop                           ; fmul r0, rf34.l, rf11 */
  0x74003040f5f9888cull,	/* ftoin r0, r0                  ; fmul r1, rf34.h, rf12 */
  0x64003081f5f998cdull,	/* ftoin r1, r1                  ; fmul r2, rf35.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c8931817c8313c0ull,	/* shl r1, r1, rf15              ; nop                         ; ldtmu.rf36 */
  0x3c897180b6808000ull,	/* or r0, r0, r1                 ; nop                         ; ldtmu.rf37 */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3d84b186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf18 */
  0x64003006bbf8090bull,	/* nop                           ; fmul r0, rf36.l, rf11 */
  0x74003040f5f9890cull,	/* ftoin r0, r0                  ; fmul r1, rf36.h, rf12 */
  0x64003081f5f9994dull,	/* ftoin r1, r1                  ; fmul r2, rf37.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c0031817c8313c0ull,	/* shl r1, r1, rf15              ; nop */
  0x3c003180b6808000ull,	/* or r0, r0, r1                 ; nop */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3d84b186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf18 */
  0x3c203186bb800000ull,	/* nop                           ; nop                         ; thrsw */
  0x3c003186bb800000ull,	/* nop                           ; nop */
  0x3c003186bb800000ull,	/* nop                           ; nop */
};
static const uint64_t scale_nowrite16_lod[] = {
  0x3d807186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf1 */
  0x3d80f186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf3 */
  0x3d813186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf4 */
  0x3d817186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf5 */
  0x3d81b186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf6 */
  0x3d81f186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf7 */
  0x3d823186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf8 */
  0x3d827186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf9 */
  0x3d82b186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf10 */
  0x3d82f186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf11 */
  0x3d833186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf12 */
  0x3d837186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf13 */
  0x3d83b186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf14 */
  0x3d83f186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf15 */
  0x3d843186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf16 */
  0x3d847186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf17 */
  0x3c003186bb800000ull,	/* nop                           ; nop */
  0x3de031807c83e010ull,	/* shl r0, rf0, -16              ; nop */
  0x3de031807d83800cull,	/* shr r0, r0, 12                ; nop */
  0x3c003181bb802000ull,	/* eidx r1                       ; nop */
  0x3c00318038808000ull,	/* add r0, r0, r1                ; nop */
  0x3c00318078830040ull,	/* min r0, r0, rf1               ; nop */
  0x3de031817d83e010ull,	/* shr r1, rf0, -16              ; nop */
  0x3c00148238e06100ull,	/* add r2, rf4, r0               ; mov rf18, r0 */
  0x3c003182fc802000ull,	/* itof r2, r2                   ; nop */
  0x3de031820583a027ull,	/* fadd r2, r2, 0x3f000000       ; nop */
  0x540014c6bbc80180ull,	/* nop                           ; fmul rf19, r2, rf6 */
  0x3c0031807c83e48aull,	/* shl r0, rf18, rf10            ; nop */
  0x3c00219438830200ull,	/* add rf20, r0, rf8             ; nop */
  0x3de021957c839004ull,	/* shl rf21, r1, 4               ; nop */
  0x3de031833883e540ull,	/* add r3, rf21, 0               ; nop */
  0x3c002196788330c0ull,	/* min rf22, r3, rf3             ; nop */
  0x3c0031833883e156ull,	/* add r3, rf5, rf22             ; nop */
  0x3c003183fc803000ull,	/* itof r3, r3                   ; nop */
  0x3de031830583b027ull,	/* fadd r3, r3, 0x3f000000       ; nop */
  0x540030c6bbcc01c0ull,	/* nop                           ; fmul r3, r3, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbec0000ull,	/* nop                           ; mov tmut, r3 */
  0x3de03946bbfc0000ull,	/* nop                           ; mov tmub, 0 */
  0x3c003a86bbf804c0ull,	/* nop                           ; mov tmuslod, rf19 */
  0x3de031833883e541ull,	/* add r3, rf21, 1               ; nop */
  0x3c002197788330c0ull,	/* min rf23, r3, rf3             ; nop */
  0x3c0031833883e157ull,	/* add r3, rf5, rf23             ; nop */
  0x3c003183fc803000ull,	/* itof r3, r3                   ; nop */
  0x3de031830583b027ull,	/* fadd r3, r3, 0x3f000000       ; nop */
  0x540030c6bbcc01c0ull,	/* nop                           ; fmul r3, r3, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbec0000ull,	/* nop                           ; mov tmut, r3 */
  0x3de03946bbfc0000ull,	/* nop                           ; mov tmub, 0 */
  0x3c003a86bbf804c0ull,	/* nop                           ; mov tmuslod, rf19 */
  0x3de031833883e542ull,	/* add r3, rf21, 2               ; nop */
  0x3c002198788330c0ull,	/* min rf24, r3, rf3             ; nop */
  0x3c0031833883e158ull,	/* add r3, rf5, rf24             ; nop */
  0x3c003183fc803000ull,	/* itof r3, r3                   ; nop */
  0x3de031830583b027ull,	/* fadd r3, r3, 0x3f000000       ; nop */
  0x540030c6bbcc01c0ull,	/* nop                           ; fmul r3, r3, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbec0000ull,	/* nop                           ; mov tmut, r3 */
  0x3de03946bbfc0000ull,	/* nop                           ; mov tmub, 0 */
  0x3c003a86bbf804c0ull,	/* nop                           ; mov tmuslod, rf19 */
  0x3de031833883e543ull,	/* add r3, rf21, 3               ; nop */
  0x3c002199788330c0ull,	/* min rf25, r3, rf3             ; nop */
  0x3c0031833883e159ull,	/* add r3, rf5, rf25             ; nop */
  0x3c003183fc803000ull,	/* itof r3, r3                   ; nop */
  0x3de031830583b027ull,	/* fadd r3, r3, 0x3f000000       ; nop */
  0x540030c6bbcc01c0ull,	/* nop                           ; fmul r3, r3, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbec0000ull,	/* nop                           ; mov tmut, r3 */
  0x3de03946bbfc0000ull,	/* nop                           ; mov tmub, 0 */
  0x3c003a86bbf804c0ull,	/* nop                           ; mov tmuslod, rf19 */
  0x0c003006bbf80589ull,	/* nop                           ; umul24 r0, rf22, rf9 */
  0x3c00219a38830500ull,	/* add rf26, r0, rf20            ; nop */
  0x0c003006bbf805c9ull,	/* nop                           ; umul24 r0, rf23, rf9 */
  0x3c00219b38830500ull,	/* add rf27, r0, rf20            ; nop */
  0x0c003006bbf80609ull,	/* nop                           ; umul24 r0, rf24, rf9 */
  0x3c00219c38830500ull,	/* add rf28, r0, rf20            ; nop */
  0x0c003006bbf80649ull,	/* nop                           ; umul24 r0, rf25, rf9 */
  0x3c00219d38830500ull,	/* add rf29, r0, rf20            ; nop */
  0x3c87b186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf30 */
  0x3c87f186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf31 */
  0x3c003186bb800000ull,	/* nop                           ; nop */
  0x64003006bbf8078bull,	/* nop                           ; fmul r0, rf30.l, rf11 */
  0x74003040f5f9878cull,	/* ftoin r0, r0                  ; fmul r1, rf30.h, rf12 */
  0x64003081f5f997cdull,	/* ftoin r1, r1                  ; fmul r2, rf31.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c8831817c8313c0ull,	/* shl r1, r1, rf15              ; nop                         ; ldtmu.rf32 */
  0x3c887180b6808000ull,	/* or r0, r0, r1                 ; nop                         ; ldtmu.rf33 */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3d84b186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf18 */
  0x64003006bbf8080bull,	/* nop                           ; fmul r0, rf32.l, rf11 */
  0x74003040f5f9880cull,	/* ftoin r0, r0                  ; fmul r1, rf32.h, rf12 */
  0x64003081f5f9984dull,	/* ftoin r1, r1                  ; fmul r2, rf33.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c88b1817c8313c0ull,	/* shl r1, r1, rf15              ; nop                         ; ldtmu.rf34 */
  0x3c88f180b6808000ull,	/* or r0, r0, r1                 ; nop                         ; ldtmu.rf35 */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3d84b186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf18 */
  0x64003006bbf8088bull,	/* nop                           ; fmul r0, rf34.l, rf11 */
  0x74003040f5f9888cull,	/* ftoin r0, r0                  ; fmul r1, rf34.h, rf12 */
  0x64003081f5f998cdull,	/* ftoin r1, r1                  ; fmul r2, rf35.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c8931817c8313c0ull,	/* shl r1, r1, rf15              ; nop                         ; ldtmu.rf36 */
  0x3c897180b6808000ull,	/* or r0, r0, r1                 ; nop                         ; ldtmu.rf37 */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3d84b186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf18 */
  0x64003006bbf8090bull,	/* nop                           ; fmul r0, rf36.l, rf11 */
  0x74003040f5f9890cull,	/* ftoin r0, r0                  ; fmul r1, rf36.h, rf12 */
  0x64003081f5f9994dull,	/* ftoin r1, r1                  ; fmul r2, rf37.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c0031817c8313c0ull,	/* shl r1, r1, rf15              ; nop */
  0x3c003180b6808000ull,	/* or r0, r0, r1                 ; nop */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3d84b186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf18 */
  0x3de021953883e544ull,	/* add rf21, rf21, 4             ; nop */
  0x3de031833883e540ull,	/* add r3, rf21, 0               ; nop */
  0x3c002196788330c0ull,	/* min rf22, r3, rf3             ; nop */
  0x3c0031833883e156ull,	/* add r3, rf5, rf22             ; nop */
  0x3c003183fc803000ull,	/* itof r3, r3                   ; nop */
  0x3de031830583b027ull,	/* fadd r3, r3, 0x3f000000       ; nop */
  0x540030c6bbcc01c0ull,	/* nop                           ; fmul r3, r3, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbec0000ull,	/* nop                           ; mov tmut, r3 */
  0x3de03946bbfc0000ull,	/* nop                           ; mov tmub, 0 */
  0x3c003a86bbf804c0ull,	/* nop                           ; mov tmuslod, rf19 */
  0x3de031833883e541ull,	/* add r3, rf21, 1               ; nop */
  0x3c002197788330c0ull,	/* min rf23, r3, rf3             ; nop */
  0x3c0031833883e157ull,	/* add r3, rf5, rf23             ; nop */
  0x3c003183fc803000ull,	/* itof r3, r3                   ; nop */
  0x3de031830583b027ull,	/* fadd r3, r3, 0x3f000000       ; nop */
  0x540030c6bbcc01c0ull,	/* nop                           ; fmul r3, r3, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbec0000ull,	/* nop                           ; mov tmut, r3 */
  0x3de03946bbfc0000ull,	/* nop                           ; mov tmub, 0 */
  0x3c003a86bbf804c0ull,	/* nop                           ; mov tmuslod, rf19 */
  0x3de031833883e542ull,	/* add r3, rf21, 2               ; nop */
  0x3c002198788330c0ull,	/* min rf24, r3, rf3             ; nop */
  0x3c0031833883e158ull,	/* add r3, rf5, rf24             ; nop */
  0x3c003183fc803000ull,	/* itof r3, r3                   ; nop */
  0x3de031830583b027ull,	/* fadd r3, r3, 0x3f000000       ; nop */
  0x540030c6bbcc01c0ull,	/* nop                           ; fmul r3, r3, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbec0000ull,	/* nop                           ; mov tmut, r3 */
  0x3de03946bbfc0000ull,	/* nop                           ; mov tmub, 0 */
  0x3c003a86bbf804c0ull,	/* nop                           ; mov tmuslod, rf19 */
  0x3de031833883e543ull,	/* add r3, rf21, 3               ; nop */
  0x3c002199788330c0ull,	/* min rf25, r3, rf3             ; nop */
  0x3c0031833883e159ull,	/* add r3, rf5, rf25             ; nop */
  0x3c003183fc803000ull,	/* itof r3, r3                   ; nop */
  0x3de031830583b027ull,	/* fadd r3, r3, 0x3f000000       ; nop */
  0x540030c6bbcc01c0ull,	/* nop                           ; fmul r3, r3, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbec0000ull,	/* nop                           ; mov tmut, r3 */
  0x3de03946bbfc0000ull,	/* nop                           ; mov tmub, 0 */
  0x3c003a86bbf804c0ull,	/* nop                           ; mov tmuslod, rf19 */
  0x0c003006bbf80589ull,	/* nop                           ; umul24 r0, rf22, rf9 */
  0x3c00219a38830500ull,	/* add rf26, r0, rf20            ; nop */
  0x0c003006bbf805c9ull,	/* nop                           ; umul24 r0, rf23, rf9 */
  0x3c00219b38830500ull,	/* add rf27, r0, rf20            ; nop */
  0x0c003006bbf80609ull,	/* nop                           ; umul24 r0, rf24, rf9 */
  0x3c00219c38830500ull,	/* add rf28, r0, rf20            ; nop */
  0x0c003006bbf80649ull,	/* nop                           ; umul24 r0, rf25, rf9 */
  0x3c00219d38830500ull,	/* add rf29, r0, rf20            ; nop */
  0x3c87b186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf30 */
  0x3c87f186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf31 */
  0x3c003186bb800000ull,	/* nop                           ; nop */
  0x64003006bbf8078bull,	/* nop                           ; fmul r0, rf30.l, rf11 */
  0x74003040f5f9878cull,	/* ftoin r0, r0                  ; fmul r1, rf30.h, rf12 */
  0x64003081f5f997cdull,	/* ftoin r1, r1                  ; fmul r2, rf31.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c8831817c8313c0ull,	/* shl r1, r1, rf15              ; nop                         ; ldtmu.rf32 */
  0x3c887180b6808000ull,	/* or r0, r0, r1                 ; nop                         ; ldtmu.rf33 */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3d84b186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf18 */
  0x64003006bbf8080bull,	/* nop                           ; fmul r0, rf32.l, rf11 */
  0x74003040f5f9880cull,	/* ftoin r0, r0                  ; fmul r1, rf32.h, rf12 */
  0x64003081f5f9984dull,	/* ftoin r1, r1                  ; fmul r2, rf33.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c88b1817c8313c0ull,	/* shl r1, r1, rf15              ; nop                         ; ldtmu.rf34 */
  0x3c88f180b6808000ull,	/* or r0, r0, r1                 ; nop                         ; ldtmu.rf35 */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3d84b186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf18 */
  0x64003006bbf8088bull,	/* nop                           ; fmul r0, rf34.l, rf11 */
  0x74003040f5f9888cull,	/* ftoin r0, r0                  ; fmul r1, rf34.h, rf12 */
  0x64003081f5f998cdull,	/* ftoin r1, r1                  ; fmul r2, rf35.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c8931817c8313c0ull,	/* shl r1, r1, rf15              ; nop                         ; ldtmu.rf36 */
  0x3c897180b6808000ull,	/* or r0, r0, r1                 ; nop                         ; ldtmu.rf37 */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3d84b186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf18 */
  0x64003006bbf8090bull,	/* nop                           ; fmul r0, rf36.l, rf11 */
  0x74003040f5f9890cull,	/* ftoin r0, r0                  ; fmul r1, rf36.h, rf12 */
  0x64003081f5f9994dull,	/* ftoin r1, r1                  ; fmul r2, rf37.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c0031817c8313c0ull,	/* shl r1, r1, rf15              ; nop */
  0x3c003180b6808000ull,	/* or r0, r0, r1                 ; nop */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3d84b186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf18 */
  0x3de021953883e544ull,	/* add rf21, rf21, 4             ; nop */
  0x3de031833883e540ull,	/* add r3, rf21, 0               ; nop */
  0x3c002196788330c0ull,	/* min rf22, r3, rf3             ; nop */
  0x3c0031833883e156ull,	/* add r3, rf5, rf22             ; nop */
  0x3c003183fc803000ull,	/* itof r3, r3                   ; nop */
  0x3de031830583b027ull,	/* fadd r3, r3, 0x3f000000       ; nop */
  0x540030c6bbcc01c0ull,	/* nop                           ; fmul r3, r3, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbec0000ull,	/* nop                           ; mov tmut, r3 */
  0x3de03946bbfc0000ull,	/* nop                           ; mov tmub, 0 */
  0x3c003a86bbf804c0ull,	/* nop                           ; mov tmuslod, rf19 */
  0x3de031833883e541ull,	/* add r3, rf21, 1               ; nop */
  0x3c002197788330c0ull,	/* min rf23, r3, rf3             ; nop */
  0x3c0031833883e157ull,	/* add r3, rf5, rf23             ; nop */
  0x3c003183fc803000ull,	/* itof r3, r3                   ; nop */
  0x3de031830583b027ull,	/* fadd r3, r3, 0x3f000000       ; nop */
  0x540030c6bbcc01c0ull,	/* nop                           ; fmul r3, r3, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbec0000ull,	/* nop                           ; mov tmut, r3 */
  0x3de03946bbfc0000ull,	/* nop                           ; mov tmub, 0 */
  0x3c003a86bbf804c0ull,	/* nop                           ; mov tmuslod, rf19 */
  0x3de031833883e542ull,	/* add r3, rf21, 2               ; nop */
  0x3c002198788330c0ull,	/* min rf24, r3, rf3             ; nop */
  0x3c0031833883e158ull,	/* add r3, rf5, rf24             ; nop */
  0x3c003183fc803000ull,	/* itof r3, r3                   ; nop */
  0x3de031830583b027ull,	/* fadd r3, r3, 0x3f000000       ; nop */
  0x540030c6bbcc01c0ull,	/* nop                           ; fmul r3, r3, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbec0000ull,	/* nop                           ; mov tmut, r3 */
  0x3de03946bbfc0000ull,	/* nop                           ; mov tmub, 0 */
  0x3c003a86bbf804c0ull,	/* nop                           ; mov tmuslod, rf19 */
  0x3de031833883e543ull,	/* add r3, rf21, 3               ; nop */
  0x3c002199788330c0ull,	/* min rf25, r3, rf3             ; nop */
  0x3c0031833883e159ull,	/* add r3, rf5, rf25             ; nop */
  0x3c003183fc803000ull,	/* itof r3, r3                   ; nop */
  0x3de031830583b027ull,	/* fadd r3, r3, 0x3f000000       ; nop */
  0x540030c6bbcc01c0ull,	/* nop                           ; fmul r3, r3, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbec0000ull,	/* nop                           ; mov tmut, r3 */
  0x3de03946bbfc0000ull,	/* nop                           ; mov tmub, 0 */
  0x3c003a86bbf804c0ull,	/* nop                           ; mov tmuslod, rf19 */
  0x0c003006bbf80589ull,	/* nop                           ; umul24 r0, rf22, rf9 */
  0x3c00219a38830500ull,	/* add rf26, r0, rf20            ; nop */
  0x0c003006bbf805c9ull,	/* nop                           ; umul24 r0, rf23, rf9 */
  0x3c00219b38830500ull,	/* add rf27, r0, rf20            ; nop */
  0x0c003006bbf80609ull,	/* nop                           ; umul24 r0, rf24, rf9 */
  0x3c00219c38830500ull,	/* add rf28, r0, rf20            ; nop */
  0x0c003006bbf80649ull,	/* nop                           ; umul24 r0, rf25, rf9 */
  0x3c00219d38830500ull,	/* add rf29, r0, rf20            ; nop */
  0x3c87b186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf30 */
  0x3c87f186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf31 */
  0x3c003186bb800000ull,	/* nop                           ; nop */
  0x64003006bbf8078bull,	/* nop                           ; fmul r0, rf30.l, rf11 */
  0x74003040f5f9878cull,	/* ftoin r0, r0                  ; fmul r1, rf30.h, rf12 */
  0x64003081f5f997cdull,	/* ftoin r1, r1                  ; fmul r2, rf31.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c8831817c8313c0ull,	/* shl r1, r1, rf15              ; nop                         ; ldtmu.rf32 */
  0x3c887180b6808000ull,	/* or r0, r0, r1                 ; nop                         ; ldtmu.rf33 */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3d84b186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf18 */
  0x64003006bbf8080bull,	/* nop                           ; fmul r0, rf32.l, rf11 */
  0x74003040f5f9880cull,	/* ftoin r0, r0                  ; fmul r1, rf32.h, rf12 */
  0x64003081f5f9984dull,	/* ftoin r1, r1                  ; fmul r2, rf33.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c88b1817c8313c0ull,	/* shl r1, r1, rf15              ; nop                         ; ldtmu.rf34 */
  0x3c88f180b6808000ull,	/* or r0, r0, r1                 ; nop                         ; ldtmu.rf35 */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3d84b186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf18 */
  0x64003006bbf8088bull,	/* nop                           ; fmul r0, rf34.l, rf11 */
  0x74003040f5f9888cull,	/* ftoin r0, r0                  ; fmul r1, rf34.h, rf12 */
  0x64003081f5f998cdull,	/* ftoin r1, r1                  ; fmul r2, rf35.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c8931817c8313c0ull,	/* shl r1, r1, rf15              ; nop                         ; ldtmu.rf36 */
  0x3c897180b6808000ull,	/* or r0, r0, r1                 ; nop                         ; ldtmu.rf37 */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3d84b186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf18 */
  0x64003006bbf8090bull,	/* nop                           ; fmul r0, rf36.l, rf11 */
  0x74003040f5f9890cull,	/* ftoin r0, r0                  ; fmul r1, rf36.h, rf12 */
  0x64003081f5f9994dull,	/* ftoin r1, r1                  ; fmul r2, rf37.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c0031817c8313c0ull,	/* shl r1, r1, rf15              ; nop */
  0x3c003180b6808000ull,	/* or r0, r0, r1                 ; nop */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3d84b186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf18 */
  0x3de021953883e544ull,	/* add rf21, rf21, 4             ; nop */
  0x3de031833883e540ull,	/* add r3, rf21, 0               ; nop */
  0x3c002196788330c0ull,	/* min rf22, r3, rf3             ; nop */
  0x3c0031833883e156ull,	/* add r3, rf5, rf22             ; nop */
  0x3c003183fc803000ull,	/* itof r3, r3                   ; nop */
  0x3de031830583b027ull,	/* fadd r3, r3, 0x3f000000       ; nop */
  0x540030c6bbcc01c0ull,	/* nop                           ; fmul r3, r3, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbec0000ull,	/* nop                           ; mov tmut, r3 */
  0x3de03946bbfc0000ull,	/* nop                           ; mov tmub, 0 */
  0x3c003a86bbf804c0ull,	/* nop                           ; mov tmuslod, rf19 */
  0x3de031833883e541ull,	/* add r3, rf21, 1               ; nop */
  0x3c002197788330c0ull,	/* min rf23, r3, rf3             ; nop */
  0x3c0031833883e157ull,	/* add r3, rf5, rf23             ; nop */
  0x3c003183fc803000ull,	/* itof r3, r3                   ; nop */
  0x3de031830583b027ull,	/* fadd r3, r3, 0x3f000000       ; nop */
  0x540030c6bbcc01c0ull,	/* nop                           ; fmul r3, r3, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbec0000ull,	/* nop                           ; mov tmut, r3 */
  0x3de03946bbfc0000ull,	/* nop                           ; mov tmub, 0 */
  0x3c003a86bbf804c0ull,	/* nop                           ; mov tmuslod, rf19 */
  0x3de031833883e542ull,	/* add r3, rf21, 2               ; nop */
  0x3c002198788330c0ull,	/* min rf24, r3, rf3             ; nop */
  0x3c0031833883e158ull,	/* add r3, rf5, rf24             ; nop */
  0x3c003183fc803000ull,	/* itof r3, r3                   ; nop */
  0x3de031830583b027ull,	/* fadd r3, r3, 0x3f000000       ; nop */
  0x540030c6bbcc01c0ull,	/* nop                           ; fmul r3, r3, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbec0000ull,	/* nop                           ; mov tmut, r3 */
  0x3de03946bbfc0000ull,	/* nop                           ; mov tmub, 0 */
  0x3c003a86bbf804c0ull,	/* nop                           ; mov tmuslod, rf19 */
  0x3de031833883e543ull,	/* add r3, rf21, 3               ; nop */
  0x3c002199788330c0ull,	/* min rf25, r3, rf3             ; nop */
  0x3c0031833883e159ull,	/* add r3, rf5, rf25             ; nop */
  0x3c003183fc803000ull,	/* itof r3, r3                   ; nop */
  0x3de031830583b027ull,	/* fadd r3, r3, 0x3f000000       ; nop */
  0x540030c6bbcc01c0ull,	/* nop                           ; fmul r3, r3, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbec0000ull,	/* nop                           ; mov tmut, r3 */
  0x3de03946bbfc0000ull,	/* nop                           ; mov tmub, 0 */
  0x3c003a86bbf804c0ull,	/* nop                           ; mov tmuslod, rf19 */
  0x0c003006bbf80589ull,	/* nop                           ; umul24 r0, rf22, rf9 */
  0x3c00219a38830500ull,	/* add rf26, r0, rf20            ; nop */
  0x0c003006bbf805c9ull,	/* nop                           ; umul24 r0, rf23, rf9 */
  0x3c00219b38830500ull,	/* add rf27, r0, rf20            ; nop */
  0x0c003006bbf80609ull,	/* nop                           ; umul24 r0, rf24, rf9 */
  0x3c00219c38830500ull,	/* add rf28, r0, rf20            ; nop */
  0x0c003006bbf80649ull,	/* nop                           ; umul24 r0, rf25, rf9 */
  0x3c00219d38830500ull,	/* add rf29, r0, rf20            ; nop */
  0x3c87b186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf30 */
  0x3c87f186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf31 */
  0x3c003186bb800000ull,	/* nop                           ; nop */
  0x64003006bbf8078bull,	/* nop                           ; fmul r0, rf30.l, rf11 */
  0x74003040f5f9878cull,	/* ftoin r0, r0                  ; fmul r1, rf30.h, rf12 */
  0x64003081f5f997cdull,	/* ftoin r1, r1                  ; fmul r2, rf31.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c8831817c8313c0ull,	/* shl r1, r1, rf15              ; nop                         ; ldtmu.rf32 */
  0x3c887180b6808000ull,	/* or r0, r0, r1                 ; nop                         ; ldtmu.rf33 */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3d84b186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf18 */
  0x64003006bbf8080bull,	/* nop                           ; fmul r0, rf32.l, rf11 */
  0x74003040f5f9880cull,	/* ftoin r0, r0                  ; fmul r1, rf32.h, rf12 */
  0x64003081f5f9984dull,	/* ftoin r1, r1                  ; fmul r2, rf33.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c88b1817c8313c0ull,	/* shl r1, r1, rf15              ; nop                         ; ldtmu.rf34 */
  0x3c88f180b6808000ull,	/* or r0, r0, r1                 ; nop                         ; ldtmu.rf35 */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3d84b186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf18 */
  0x64003006bbf8088bull,	/* nop                           ; fmul r0, rf34.l, rf11 */
  0x74003040f5f9888cull,	/* ftoin r0, r0                  ; fmul r1, rf34.h, rf12 */
  0x64003081f5f998cdull,	/* ftoin r1, r1                  ; fmul r2, rf35.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c8931817c8313c0ull,	/* shl r1, r1, rf15              ; nop                         ; ldtmu.rf36 */
  0x3c897180b6808000ull,	/* or r0, r0, r1                 ; nop                         ; ldtmu.rf37 */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3d84b186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf18 */
  0x64003006bbf8090bull,	/* nop                           ; fmul r0, rf36.l, rf11 */
  0x74003040f5f9890cull,	/* ftoin r0, r0                  ; fmul r1, rf36.h, rf12 */
  0x64003081f5f9994dull,	/* ftoin r1, r1                  ; fmul r2, rf37.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c0031817c8313c0ull,	/* shl r1, r1, rf15              ; nop */
  0x3c003180b6808000ull,	/* or r0, r0, r1                 ; nop */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3d84b186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf18 */
  0x3c203186bb800000ull,	/* nop                           ; nop                         ; thrsw */
  0x3c003186bb800000ull,	/* nop                           ; nop */
  0x3c003186bb800000ull,	/* nop                           ; nop */
};
static const uint64_t scale_full16_lod[] = {
  0x3d807186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf1 */
  0x3d80f186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf3 */
  0x3d813186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf4 */
  0x3d817186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf5 */
  0x3d81b186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf6 */
  0x3d81f186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf7 */
  0x3d823186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf8 */
  0x3d827186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf9 */
  0x3d82b186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf10 */
  0x3d82f186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf11 */
  0x3d833186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf12 */
  0x3d837186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf13 */
  0x3d83b186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf14 */
  0x3d83f186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf15 */
  0x3d843186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf16 */
  0x3d847186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf17 */
  0x3c003186bb800000ull,	/* nop                           ; nop */
  0x3de031807c83e010ull,	/* shl r0, rf0, -16              ; nop */
  0x3de031807d83800cull,	/* shr r0, r0, 12                ; nop */
  0x3c003181bb802000ull,	/* eidx r1                       ; nop */
  0x3c00318038808000ull,	/* add r0, r0, r1                ; nop */
  0x3c00318078830040ull,	/* min r0, r0, rf1               ; nop */
  0x3de031817d83e010ull,	/* shr r1, rf0, -16              ; nop */
  0x3c00148238e06100ull,	/* add r2, rf4, r0               ; mov rf18, r0 */
  0x3c003182fc802000ull,	/* itof r2, r2                   ; nop */
  0x3de031820583a027ull,	/* fadd r2, r2, 0x3f000000       ; nop */
  0x540014c6bbc80180ull,	/* nop                           ; fmul rf19, r2, rf6 */
  0x3c0031807c83e48aull,	/* shl r0, rf18, rf10            ; nop */
  0x3c00219438830200ull,	/* add rf20, r0, rf8             ; nop */
  0x3de021957c839004ull,	/* shl rf21, r1, 4               ; nop */
  0x3de031833883e540ull,	/* add r3, rf21, 0               ; nop */
  0x3c002196788330c0ull,	/* min rf22, r3, rf3             ; nop */
  0x3c0031833883e156ull,	/* add r3, rf5, rf22             ; nop */
  0x3c003183fc803000ull,	/* itof r3, r3                   ; nop */
  0x3de031830583b027ull,	/* fadd r3, r3, 0x3f000000       ; nop */
  0x540030c6bbcc01c0ull,	/* nop                           ; fmul r3, r3, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbec0000ull,	/* nop                           ; mov tmut, r3 */
  0x3de03946bbfc0000ull,	/* nop                           ; mov tmub, 0 */
  0x3c003a86bbf804c0ull,	/* nop                           ; mov tmuslod, rf19 */
  0x3de031833883e541ull,	/* add r3, rf21, 1               ; nop */
  0x3c002197788330c0ull,	/* min rf23, r3, rf3             ; nop */
  0x3c0031833883e157ull,	/* add r3, rf5, rf23             ; nop */
  0x3c003183fc803000ull,	/* itof r3, r3                   ; nop */
  0x3de031830583b027ull,	/* fadd r3, r3, 0x3f000000       ; nop */
  0x540030c6bbcc01c0ull,	/* nop                           ; fmul r3, r3, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbec0000ull,	/* nop                           ; mov tmut, r3 */
  0x3de03946bbfc0000ull,	/* nop                           ; mov tmub, 0 */
  0x3c003a86bbf804c0ull,	/* nop                           ; mov tmuslod, rf19 */
  0x3de031833883e542ull,	/* add r3, rf21, 2               ; nop */
  0x3c002198788330c0ull,	/* min rf24, r3, rf3             ; nop */
  0x3c0031833883e158ull,	/* add r3, rf5, rf24             ; nop */
  0x3c003183fc803000ull,	/* itof r3, r3                   ; nop */
  0x3de031830583b027ull,	/* fadd r3, r3, 0x3f000000       ; nop */
  0x540030c6bbcc01c0ull,	/* nop                           ; fmul r3, r3, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbec0000ull,	/* nop                           ; mov tmut, r3 */
  0x3de03946bbfc0000ull,	/* nop                           ; mov tmub, 0 */
  0x3c003a86bbf804c0ull,	/* nop                           ; mov tmuslod, rf19 */
  0x3de031833883e543ull,	/* add r3, rf21, 3               ; nop */
  0x3c002199788330c0ull,	/* min rf25, r3, rf3             ; nop */
  0x3c0031833883e159ull,	/* add r3, rf5, rf25             ; nop */
  0x3c003183fc803000ull,	/* itof r3, r3                   ; nop */
  0x3de031830583b027ull,	/* fadd r3, r3, 0x3f000000       ; nop */
  0x540030c6bbcc01c0ull,	/* nop                           ; fmul r3, r3, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbec0000ull,	/* nop                           ; mov tmut, r3 */
  0x3de03946bbfc0000ull,	/* nop                           ; mov tmub, 0 */
  0x3c003a86bbf804c0ull,	/* nop                           ; mov tmuslod, rf19 */
  0x0c003006bbf80589ull,	/* nop                           ; umul24 r0, rf22, rf9 */
  0x3c00219a38830500ull,	/* add rf26, r0, rf20            ; nop */
  0x0c003006bbf805c9ull,	/* nop                           ; umul24 r0, rf23, rf9 */
  0x3c00219b38830500ull,	/* add rf27, r0, rf20            ; nop */
  0x0c003006bbf80609ull,	/* nop                           ; umul24 r0, rf24, rf9 */
  0x3c00219c38830500ull,	/* add rf28, r0, rf20            ; nop */
  0x0c003006bbf80649ull,	/* nop                           ; umul24 r0, rf25, rf9 */
  0x3c00219d38830500ull,	/* add rf29, r0, rf20            ; nop */
  0x3c87b186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf30 */
  0x3c87f186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf31 */
  0x3c003186bb800000ull,	/* nop                           ; nop */
  0x64003006bbf8078bull,	/* nop                           ; fmul r0, rf30.l, rf11 */
  0x74003040f5f9878cull,	/* ftoin r0, r0                  ; fmul r1, rf30.h, rf12 */
  0x64003081f5f997cdull,	/* ftoin r1, r1                  ; fmul r2, rf31.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c8831817c8313c0ull,	/* shl r1, r1, rf15              ; nop                         ; ldtmu.rf32 */
  0x3c887180b6808000ull,	/* or r0, r0, r1                 ; nop                         ; ldtmu.rf33 */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3c00318bb6830440ull,	/* or tmud, r0, rf17             ; nop */
  0x3c003346bbf80680ull,	/* nop                           ; mov tmuau, rf26 */
  0x64003006bbf8080bull,	/* nop                           ; fmul r0, rf32.l, rf11 */
  0x74003040f5f9880cull,	/* ftoin r0, r0                  ; fmul r1, rf32.h, rf12 */
  0x64003081f5f9984dull,	/* ftoin r1, r1                  ; fmul r2, rf33.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c88b1817c8313c0ull,	/* shl r1, r1, rf15              ; nop                         ; ldtmu.rf34 */
  0x3c88f180b6808000ull,	/* or r0, r0, r1                 ; nop                         ; ldtmu.rf35 */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3c00318bb6830440ull,	/* or tmud, r0, rf17             ; nop */
  0x3c003346bbf806c0ull,	/* nop                           ; mov tmuau, rf27 */
  0x64003006bbf8088bull,	/* nop                           ; fmul r0, rf34.l, rf11 */
  0x74003040f5f9888cull,	/* ftoin r0, r0                  ; fmul r1, rf34.h, rf12 */
  0x64003081f5f998cdull,	/* ftoin r1, r1                  ; fmul r2, rf35.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c8931817c8313c0ull,	/* shl r1, r1, rf15              ; nop                         ; ldtmu.rf36 */
  0x3c897180b6808000ull,	/* or r0, r0, r1                 ; nop                         ; ldtmu.rf37 */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3c00318bb6830440ull,	/* or tmud, r0, rf17             ; nop */
  0x3c003346bbf80700ull,	/* nop                           ; mov tmuau, rf28 */
  0x64003006bbf8090bull,	/* nop                           ; fmul r0, rf36.l, rf11 */
  0x74003040f5f9890cull,	/* ftoin r0, r0                  ; fmul r1, rf36.h, rf12 */
  0x64003081f5f9994dull,	/* ftoin r1, r1                  ; fmul r2, rf37.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c0031817c8313c0ull,	/* shl r1, r1, rf15              ; nop */
  0x3c003180b6808000ull,	/* or r0, r0, r1                 ; nop */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3c00318bb6830440ull,	/* or tmud, r0, rf17             ; nop */
  0x3c003346bbf80740ull,	/* nop                           ; mov tmuau, rf29 */
  0x3de021953883e544ull,	/* add rf21, rf21, 4             ; nop */
  0x3de031833883e540ull,	/* add r3, rf21, 0               ; nop */
  0x3c002196788330c0ull,	/* min rf22, r3, rf3             ; nop */
  0x3c0031833883e156ull,	/* add r3, rf5, rf22             ; nop */
  0x3c003183fc803000ull,	/* itof r3, r3                   ; nop */
  0x3de031830583b027ull,	/* fadd r3, r3, 0x3f000000       ; nop */
  0x540030c6bbcc01c0ull,	/* nop                           ; fmul r3, r3, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbec0000ull,	/* nop                           ; mov tmut, r3 */
  0x3de03946bbfc0000ull,	/* nop                           ; mov tmub, 0 */
  0x3c003a86bbf804c0ull,	/* nop                           ; mov tmuslod, rf19 */
  0x3de031833883e541ull,	/* add r3, rf21, 1               ; nop */
  0x3c002197788330c0ull,	/* min rf23, r3, rf3             ; nop */
  0x3c0031833883e157ull,	/* add r3, rf5, rf23             ; nop */
  0x3c003183fc803000ull,	/* itof r3, r3                   ; nop */
  0x3de031830583b027ull,	/* fadd r3, r3, 0x3f000000       ; nop */
  0x540030c6bbcc01c0ull,	/* nop                           ; fmul r3, r3, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbec0000ull,	/* nop                           ; mov tmut, r3 */
  0x3de03946bbfc0000ull,	/* nop                           ; mov tmub, 0 */
  0x3c003a86bbf804c0ull,	/* nop                           ; mov tmuslod, rf19 */
  0x3de031833883e542ull,	/* add r3, rf21, 2               ; nop */
  0x3c002198788330c0ull,	/* min rf24, r3, rf3             ; nop */
  0x3c0031833883e158ull,	/* add r3, rf5, rf24             ; nop */
  0x3c003183fc803000ull,	/* itof r3, r3                   ; nop */
  0x3de031830583b027ull,	/* fadd r3, r3, 0x3f000000       ; nop */
  0x540030c6bbcc01c0ull,	/* nop                           ; fmul r3, r3, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbec0000ull,	/* nop                           ; mov tmut, r3 */
  0x3de03946bbfc0000ull,	/* nop                           ; mov tmub, 0 */
  0x3c003a86bbf804c0ull,	/* nop                           ; mov tmuslod, rf19 */
  0x3de031833883e543ull,	/* add r3, rf21, 3               ; nop */
  0x3c002199788330c0ull,	/* min rf25, r3, rf3             ; nop */
  0x3c0031833883e159ull,	/* add r3, rf5, rf25             ; nop */
  0x3c003183fc803000ull,	/* itof r3, r3                   ; nop */
  0x3de031830583b027ull,	/* fadd r3, r3, 0x3f000000       ; nop */
  0x540030c6bbcc01c0ull,	/* nop                           ; fmul r3, r3, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbec0000ull,	/* nop                           ; mov tmut, r3 */
  0x3de03946bbfc0000ull,	/* nop                           ; mov tmub, 0 */
  0x3c003a86bbf804c0ull,	/* nop                           ; mov tmuslod, rf19 */
  0x0c003006bbf80589ull,	/* nop                           ; umul24 r0, rf22, rf9 */
  0x3c00219a38830500ull,	/* add rf26, r0, rf20            ; nop */
  0x0c003006bbf805c9ull,	/* nop                           ; umul24 r0, rf23, rf9 */
  0x3c00219b38830500ull,	/* add rf27, r0, rf20            ; nop */
  0x0c003006bbf80609ull,	/* nop                           ; umul24 r0, rf24, rf9 */
  0x3c00219c38830500ull,	/* add rf28, r0, rf20            ; nop */
  0x0c003006bbf80649ull,	/* nop                           ; umul24 r0, rf25, rf9 */
  0x3c00219d38830500ull,	/* add rf29, r0, rf20            ; nop */
  0x3c87b186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf30 */
  0x3c87f186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf31 */
  0x3c003186bb800000ull,	/* nop                           ; nop */
  0x64003006bbf8078bull,	/* nop                           ; fmul r0, rf30.l, rf11 */
  0x74003040f5f9878cull,	/* ftoin r0, r0                  ; fmul r1, rf30.h, rf12 */
  0x64003081f5f997cdull,	/* ftoin r1, r1                  ; fmul r2, rf31.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c8831817c8313c0ull,	/* shl r1, r1, rf15              ; nop                         ; ldtmu.rf32 */
  0x3c887180b6808000ull,	/* or r0, r0, r1                 ; nop                         ; ldtmu.rf33 */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3c00318bb6830440ull,	/* or tmud, r0, rf17             ; nop */
  0x3c003346bbf80680ull,	/* nop                           ; mov tmuau, rf26 */
  0x64003006bbf8080bull,	/* nop                           ; fmul r0, rf32.l, rf11 */
  0x74003040f5f9880cull,	/* ftoin r0, r0                  ; fmul r1, rf32.h, rf12 */
  0x64003081f5f9984dull,	/* ftoin r1, r1                  ; fmul r2, rf33.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c88b1817c8313c0ull,	/* shl r1, r1, rf15              ; nop                         ; ldtmu.rf34 */
  0x3c88f180b6808000ull,	/* or r0, r0, r1                 ; nop                         ; ldtmu.rf35 */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3c00318bb6830440ull,	/* or tmud, r0, rf17             ; nop */
  0x3c003346bbf806c0ull,	/* nop                           ; mov tmuau, rf27 */
  0x64003006bbf8088bull,	/* nop                           ; fmul r0, rf34.l, rf11 */
  0x74003040f5f9888cull,	/* ftoin r0, r0                  ; fmul r1, rf34.h, rf12 */
  0x64003081f5f998cdull,	/* ftoin r1, r1                  ; fmul r2, rf35.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c8931817c8313c0ull,	/* shl r1, r1, rf15              ; nop                         ; ldtmu.rf36 */
  0x3c897180b6808000ull,	/* or r0, r0, r1                 ; nop                         ; ldtmu.rf37 */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3c00318bb6830440ull,	/* or tmud, r0, rf17             ; nop */
  0x3c003346bbf80700ull,	/* nop                           ; mov tmuau, rf28 */
  0x64003006bbf8090bull,	/* nop                           ; fmul r0, rf36.l, rf11 */
  0x74003040f5f9890cull,	/* ftoin r0, r0                  ; fmul r1, rf36.h, rf12 */
  0x64003081f5f9994dull,	/* ftoin r1, r1                  ; fmul r2, rf37.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c0031817c8313c0ull,	/* shl r1, r1, rf15              ; nop */
  0x3c003180b6808000ull,	/* or r0, r0, r1                 ; nop */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3c00318bb6830440ull,	/* or tmud, r0, rf17             ; nop */
  0x3c003346bbf80740ull,	/* nop                           ; mov tmuau, rf29 */
  0x3de021953883e544ull,	/* add rf21, rf21, 4             ; nop */
  0x3de031833883e540ull,	/* add r3, rf21, 0               ; nop */
  0x3c002196788330c0ull,	/* min rf22, r3, rf3             ; nop */
  0x3c0031833883e156ull,	/* add r3, rf5, rf22             ; nop */
  0x3c003183fc803000ull,	/* itof r3, r3                   ; nop */
  0x3de031830583b027ull,	/* fadd r3, r3, 0x3f000000       ; nop */
  0x540030c6bbcc01c0ull,	/* nop                           ; fmul r3, r3, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbec0000ull,	/* nop                           ; mov tmut, r3 */
  0x3de03946bbfc0000ull,	/* nop                           ; mov tmub, 0 */
  0x3c003a86bbf804c0ull,	/* nop                           ; mov tmuslod, rf19 */
  0x3de031833883e541ull,	/* add r3, rf21, 1               ; nop */
  0x3c002197788330c0ull,	/* min rf23, r3, rf3             ; nop */
  0x3c0031833883e157ull,	/* add r3, rf5, rf23             ; nop */
  0x3c003183fc803000ull,	/* itof r3, r3                   ; nop */
  0x3de031830583b027ull,	/* fadd r3, r3, 0x3f000000       ; nop */
  0x540030c6bbcc01c0ull,	/* nop                           ; fmul r3, r3, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbec0000ull,	/* nop                           ; mov tmut, r3 */
  0x3de03946bbfc0000ull,	/* nop                           ; mov tmub, 0 */
  0x3c003a86bbf804c0ull,	/* nop                           ; mov tmuslod, rf19 */
  0x3de031833883e542ull,	/* add r3, rf21, 2               ; nop */
  0x3c002198788330c0ull,	/* min rf24, r3, rf3             ; nop */
  0x3c0031833883e158ull,	/* add r3, rf5, rf24             ; nop */
  0x3c003183fc803000ull,	/* itof r3, r3                   ; nop */
  0x3de031830583b027ull,	/* fadd r3, r3, 0x3f000000       ; nop */
  0x540030c6bbcc01c0ull,	/* nop                           ; fmul r3, r3, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbec0000ull,	/* nop                           ; mov tmut, r3 */
  0x3de03946bbfc0000ull,	/* nop                           ; mov tmub, 0 */
  0x3c003a86bbf804c0ull,	/* nop                           ; mov tmuslod, rf19 */
  0x3de031833883e543ull,	/* add r3, rf21, 3               ; nop */
  0x3c002199788330c0ull,	/* min rf25, r3, rf3             ; nop */
  0x3c0031833883e159ull,	/* add r3, rf5, rf25             ; nop */
  0x3c003183fc803000ull,	/* itof r3, r3                   ; nop */
  0x3de031830583b027ull,	/* fadd r3, r3, 0x3f000000       ; nop */
  0x540030c6bbcc01c0ull,	/* nop                           ; fmul r3, r3, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbec0000ull,	/* nop                           ; mov tmut, r3 */
  0x3de03946bbfc0000ull,	/* nop                           ; mov tmub, 0 */
  0x3c003a86bbf804c0ull,	/* nop                           ; mov tmuslod, rf19 */
  0x0c003006bbf80589ull,	/* nop                           ; umul24 r0, rf22, rf9 */
  0x3c00219a38830500ull,	/* add rf26, r0, rf20            ; nop */
  0x0c003006bbf805c9ull,	/* nop                           ; umul24 r0, rf23, rf9 */
  0x3c00219b38830500ull,	/* add rf27, r0, rf20            ; nop */
  0x0c003006bbf80609ull,	/* nop                           ; umul24 r0, rf24, rf9 */
  0x3c00219c38830500ull,	/* add rf28, r0, rf20            ; nop */
  0x0c003006bbf80649ull,	/* nop                           ; umul24 r0, rf25, rf9 */
  0x3c00219d38830500ull,	/* add rf29, r0, rf20            ; nop */
  0x3c87b186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf30 */
  0x3c87f186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf31 */
  0x3c003186bb800000ull,	/* nop                           ; nop */
  0x64003006bbf8078bull,	/* nop                           ; fmul r0, rf30.l, rf11 */
  0x74003040f5f9878cull,	/* ftoin r0, r0                  ; fmul r1, rf30.h, rf12 */
  0x64003081f5f997cdull,	/* ftoin r1, r1                  ; fmul r2, rf31.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c8831817c8313c0ull,	/* shl r1, r1, rf15              ; nop                         ; ldtmu.rf32 */
  0x3c887180b6808000ull,	/* or r0, r0, r1                 ; nop                         ; ldtmu.rf33 */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3c00318bb6830440ull,	/* or tmud, r0, rf17             ; nop */
  0x3c003346bbf80680ull,	/* nop                           ; mov tmuau, rf26 */
  0x64003006bbf8080bull,	/* nop                           ; fmul r0, rf32.l, rf11 */
  0x74003040f5f9880cull,	/* ftoin r0, r0                  ; fmul r1, rf32.h, rf12 */
  0x64003081f5f9984dull,	/* ftoin r1, r1                  ; fmul r2, rf33.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c88b1817c8313c0ull,	/* shl r1, r1, rf15              ; nop                         ; ldtmu.rf34 */
  0x3c88f180b6808000ull,	/* or r0, r0, r1                 ; nop                         ; ldtmu.rf35 */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3c00318bb6830440ull,	/* or tmud, r0, rf17             ; nop */
  0x3c003346bbf806c0ull,	/* nop                           ; mov tmuau, rf27 */
  0x64003006bbf8088bull,	/* nop                           ; fmul r0, rf34.l, rf11 */
  0x74003040f5f9888cull,	/* ftoin r0, r0                  ; fmul r1, rf34.h, rf12 */
  0x64003081f5f998cdull,	/* ftoin r1, r1                  ; fmul r2, rf35.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c8931817c8313c0ull,	/* shl r1, r1, rf15              ; nop                         ; ldtmu.rf36 */
  0x3c897180b6808000ull,	/* or r0, r0, r1                 ; nop                         ; ldtmu.rf37 */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3c00318bb6830440ull,	/* or tmud, r0, rf17             ; nop */
  0x3c003346bbf80700ull,	/* nop                           ; mov tmuau, rf28 */
  0x64003006bbf8090bull,	/* nop                           ; fmul r0, rf36.l, rf11 */
  0x74003040f5f9890cull,	/* ftoin r0, r0                  ; fmul r1, rf36.h, rf12 */
  0x64003081f5f9994dull,	/* ftoin r1, r1                  ; fmul r2, rf37.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c0031817c8313c0ull,	/* shl r1, r1, rf15              ; nop */
  0x3c003180b6808000ull,	/* or r0, r0, r1                 ; nop */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3c00318bb6830440ull,	/* or tmud, r0, rf17             ; nop */
  0x3c003346bbf80740ull,	/* nop                           ; mov tmuau, rf29 */
  0x3de021953883e544ull,	/* add rf21, rf21, 4             ; nop */
  0x3de031833883e540ull,	/* add r3, rf21, 0               ; nop */
  0x3c002196788330c0ull,	/* min rf22, r3, rf3             ; nop */
  0x3c0031833883e156ull,	/* add r3, rf5, rf22             ; nop */
  0x3c003183fc803000ull,	/* itof r3, r3                   ; nop */
  0x3de031830583b027ull,	/* fadd r3, r3, 0x3f000000       ; nop */
  0x540030c6bbcc01c0ull,	/* nop                           ; fmul r3, r3, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbec0000ull,	/* nop                           ; mov tmut, r3 */
  0x3de03946bbfc0000ull,	/* nop                           ; mov tmub, 0 */
  0x3c003a86bbf804c0ull,	/* nop                           ; mov tmuslod, rf19 */
  0x3de031833883e541ull,	/* add r3, rf21, 1               ; nop */
  0x3c002197788330c0ull,	/* min rf23, r3, rf3             ; nop */
  0x3c0031833883e157ull,	/* add r3, rf5, rf23             ; nop */
  0x3c003183fc803000ull,	/* itof r3, r3                   ; nop */
  0x3de031830583b027ull,	/* fadd r3, r3, 0x3f000000       ; nop */
  0x540030c6bbcc01c0ull,	/* nop                           ; fmul r3, r3, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbec0000ull,	/* nop                           ; mov tmut, r3 */
  0x3de03946bbfc0000ull,	/* nop                           ; mov tmub, 0 */
  0x3c003a86bbf804c0ull,	/* nop                           ; mov tmuslod, rf19 */
  0x3de031833883e542ull,	/* add r3, rf21, 2               ; nop */
  0x3c002198788330c0ull,	/* min rf24, r3, rf3             ; nop */
  0x3c0031833883e158ull,	/* add r3, rf5, rf24             ; nop */
  0x3c003183fc803000ull,	/* itof r3, r3                   ; nop */
  0x3de031830583b027ull,	/* fadd r3, r3, 0x3f000000       ; nop */
  0x540030c6bbcc01c0ull,	/* nop                           ; fmul r3, r3, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbec0000ull,	/* nop                           ; mov tmut, r3 */
  0x3de03946bbfc0000ull,	/* nop                           ; mov tmub, 0 */
  0x3c003a86bbf804c0ull,	/* nop                           ; mov tmuslod, rf19 */
  0x3de031833883e543ull,	/* add r3, rf21, 3               ; nop */
  0x3c002199788330c0ull,	/* min rf25, r3, rf3             ; nop */
  0x3c0031833883e159ull,	/* add r3, rf5, rf25             ; nop */
  0x3c003183fc803000ull,	/* itof r3, r3                   ; nop */
  0x3de031830583b027ull,	/* fadd r3, r3, 0x3f000000       ; nop */
  0x540030c6bbcc01c0ull,	/* nop                           ; fmul r3, r3, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbec0000ull,	/* nop                           ; mov tmut, r3 */
  0x3de03946bbfc0000ull,	/* nop                           ; mov tmub, 0 */
  0x3c003a86bbf804c0ull,	/* nop                           ; mov tmuslod, rf19 */
  0x0c003006bbf80589ull,	/* nop                           ; umul24 r0, rf22, rf9 */
  0x3c00219a38830500ull,	/* add rf26, r0, rf20            ; nop */
  0x0c003006bbf805c9ull,	/* nop                           ; umul24 r0, rf23, rf9 */
  0x3c00219b38830500ull,	/* add rf27, r0, rf20            ; nop */
  0x0c003006bbf80609ull,	/* nop                           ; umul24 r0, rf24, rf9 */
  0x3c00219c38830500ull,	/* add rf28, r0, rf20            ; nop */
  0x0c003006bbf80649ull,	/* nop                           ; umul24 r0, rf25, rf9 */
  0x3c00219d38830500ull,	/* add rf29, r0, rf20            ; nop */
  0x3c87b186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf30 */
  0x3c87f186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf31 */
  0x3c003186bb800000ull,	/* nop                           ; nop */
  0x64003006bbf8078bull,	/* nop                           ; fmul r0, rf30.l, rf11 */
  0x74003040f5f9878cull,	/* ftoin r0, r0                  ; fmul r1, rf30.h, rf12 */
  0x64003081f5f997cdull,	/* ftoin r1, r1                  ; fmul r2, rf31.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c8831817c8313c0ull,	/* shl r1, r1, rf15              ; nop                         ; ldtmu.rf32 */
  0x3c887180b6808000ull,	/* or r0, r0, r1                 ; nop                         ; ldtmu.rf33 */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3c00318bb6830440ull,	/* or tmud, r0, rf17             ; nop */
  0x3c003346bbf80680ull,	/* nop                           ; mov tmuau, rf26 */
  0x64003006bbf8080bull,	/* nop                           ; fmul r0, rf32.l, rf11 */
  0x74003040f5f9880cull,	/* ftoin r0, r0                  ; fmul r1, rf32.h, rf12 */
  0x64003081f5f9984dull,	/* ftoin r1, r1                  ; fmul r2, rf33.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c88b1817c8313c0ull,	/* shl r1, r1, rf15              ; nop                         ; ldtmu.rf34 */
  0x3c88f180b6808000ull,	/* or r0, r0, r1                 ; nop                         ; ldtmu.rf35 */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3c00318bb6830440ull,	/* or tmud, r0, rf17             ; nop */
  0x3c003346bbf806c0ull,	/* nop                           ; mov tmuau, rf27 */
  0x64003006bbf8088bull,	/* nop                           ; fmul r0, rf34.l, rf11 */
  0x74003040f5f9888cull,	/* ftoin r0, r0                  ; fmul r1, rf34.h, rf12 */
  0x64003081f5f998cdull,	/* ftoin r1, r1                  ; fmul r2, rf35.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c8931817c8313c0ull,	/* shl r1, r1, rf15              ; nop                         ; ldtmu.rf36 */
  0x3c897180b6808000ull,	/* or r0, r0, r1                 ; nop                         ; ldtmu.rf37 */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3c00318bb6830440ull,	/* or tmud, r0, rf17             ; nop */
  0x3c003346bbf80700ull,	/* nop                           ; mov tmuau, rf28 */
  0x64003006bbf8090bull,	/* nop                           ; fmul r0, rf36.l, rf11 */
  0x74003040f5f9890cull,	/* ftoin r0, r0                  ; fmul r1, rf36.h, rf12 */
  0x64003081f5f9994dull,	/* ftoin r1, r1                  ; fmul r2, rf37.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c0031817c8313c0ull,	/* shl r1, r1, rf15              ; nop */
  0x3c003180b6808000ull,	/* or r0, r0, r1                 ; nop */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3c00318bb6830440ull,	/* or tmud, r0, rf17             ; nop */
  0x3c003346bbf80740ull,	/* nop                           ; mov tmuau, rf29 */
  0x3c003186bb815000ull,	/* tmuwt -                       ; nop */
  0x3c203186bb800000ull,	/* nop                           ; nop                         ; thrsw */
  0x3c003186bb800000ull,	/* nop                           ; nop */
  0x3c003186bb800000ull,	/* nop                           ; nop */
};
static const uint64_t scale_empty[] = {
  0x3c203186bb800000ull,	/* nop                           ; nop                         ; thrsw */
  0x3c003186bb800000ull,	/* nop                           ; nop */
  0x3c003186bb800000ull,	/* nop                           ; nop */
};
static const uint64_t scale_diag_same[] = {
  0x3d807186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf1 */
  0x3d80f186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf3 */
  0x3d813186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf4 */
  0x3d817186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf5 */
  0x3d81b186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf6 */
  0x3d81f186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf7 */
  0x3d823186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf8 */
  0x3d827186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf9 */
  0x3d82b186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf10 */
  0x3d82f186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf11 */
  0x3d833186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf12 */
  0x3d837186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf13 */
  0x3d83b186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf14 */
  0x3d83f186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf15 */
  0x3d843186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf16 */
  0x3d847186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf17 */
  0x3c003186bb800000ull,	/* nop                           ; nop */
  0x3de031807c83e010ull,	/* shl r0, rf0, -16              ; nop */
  0x3de031807d83800cull,	/* shr r0, r0, 12                ; nop */
  0x3c003181bb802000ull,	/* eidx r1                       ; nop */
  0x3c00318038808000ull,	/* add r0, r0, r1                ; nop */
  0x3c00318078830040ull,	/* min r0, r0, rf1               ; nop */
  0x3de031817d83e010ull,	/* shr r1, rf0, -16              ; nop */
  0x3de021957c839004ull,	/* shl rf21, r1, 4               ; nop */
  0x3c00318238806100ull,	/* add r2, rf4, r0               ; nop */
  0x3c003182fc802000ull,	/* itof r2, r2                   ; nop */
  0x3de031820583a027ull,	/* fadd r2, r2, 0x3f000000       ; nop */
  0x540014c6bbc80180ull,	/* nop                           ; fmul rf19, r2, rf6 */
  0x3de014c6bbfc0027ull,	/* nop                           ; mov rf19, 0x3f000000 */
  0x3de031833883e540ull,	/* add r3, rf21, 0               ; nop */
  0x3c003183788330c0ull,	/* min r3, r3, rf3               ; nop */
  0x3c0031833881e140ull,	/* add r3, rf5, r3               ; nop */
  0x3c003183fc803000ull,	/* itof r3, r3                   ; nop */
  0x3de031830583b027ull,	/* fadd r3, r3, 0x3f000000       ; nop */
  0x540030c6bbcc01c0ull,	/* nop                           ; fmul r3, r3, rf7 */
  0x3de030c6bbfc0027ull,	/* nop                           ; mov r3, 0x3f000000 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbec0000ull,	/* nop                           ; mov tmut, r3 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3de031833883e541ull,	/* add r3, rf21, 1               ; nop */
  0x3c003183788330c0ull,	/* min r3, r3, rf3               ; nop */
  0x3c0031833881e140ull,	/* add r3, rf5, r3               ; nop */
  0x3c003183fc803000ull,	/* itof r3, r3                   ; nop */
  0x3de031830583b027ull,	/* fadd r3, r3, 0x3f000000       ; nop */
  0x540030c6bbcc01c0ull,	/* nop                           ; fmul r3, r3, rf7 */
  0x3de030c6bbfc0027ull,	/* nop                           ; mov r3, 0x3f000000 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbec0000ull,	/* nop                           ; mov tmut, r3 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3de031833883e542ull,	/* add r3, rf21, 2               ; nop */
  0x3c003183788330c0ull,	/* min r3, r3, rf3               ; nop */
  0x3c0031833881e140ull,	/* add r3, rf5, r3               ; nop */
  0x3c003183fc803000ull,	/* itof r3, r3                   ; nop */
  0x3de031830583b027ull,	/* fadd r3, r3, 0x3f000000       ; nop */
  0x540030c6bbcc01c0ull,	/* nop                           ; fmul r3, r3, rf7 */
  0x3de030c6bbfc0027ull,	/* nop                           ; mov r3, 0x3f000000 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbec0000ull,	/* nop                           ; mov tmut, r3 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3de031833883e543ull,	/* add r3, rf21, 3               ; nop */
  0x3c003183788330c0ull,	/* min r3, r3, rf3               ; nop */
  0x3c0031833881e140ull,	/* add r3, rf5, r3               ; nop */
  0x3c003183fc803000ull,	/* itof r3, r3                   ; nop */
  0x3de031830583b027ull,	/* fadd r3, r3, 0x3f000000       ; nop */
  0x540030c6bbcc01c0ull,	/* nop                           ; fmul r3, r3, rf7 */
  0x3de030c6bbfc0027ull,	/* nop                           ; mov r3, 0x3f000000 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbec0000ull,	/* nop                           ; mov tmut, r3 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3c87b186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf30 */
  0x3c87f186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf31 */
  0x3c883186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf32 */
  0x3c887186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf33 */
  0x3c88b186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf34 */
  0x3c88f186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf35 */
  0x3c893186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf36 */
  0x3c897186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf37 */
  0x3d84b186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf18 */
  0x3d84b186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf18 */
  0x3d84b186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf18 */
  0x3d84b186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf18 */
  0x3de031833883e544ull,	/* add r3, rf21, 4               ; nop */
  0x3c003183788330c0ull,	/* min r3, r3, rf3               ; nop */
  0x3c0031833881e140ull,	/* add r3, rf5, r3               ; nop */
  0x3c003183fc803000ull,	/* itof r3, r3                   ; nop */
  0x3de031830583b027ull,	/* fadd r3, r3, 0x3f000000       ; nop */
  0x540030c6bbcc01c0ull,	/* nop                           ; fmul r3, r3, rf7 */
  0x3de030c6bbfc0027ull,	/* nop                           ; mov r3, 0x3f000000 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbec0000ull,	/* nop                           ; mov tmut, r3 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3de031833883e545ull,	/* add r3, rf21, 5               ; nop */
  0x3c003183788330c0ull,	/* min r3, r3, rf3               ; nop */
  0x3c0031833881e140ull,	/* add r3, rf5, r3               ; nop */
  0x3c003183fc803000ull,	/* itof r3, r3                   ; nop */
  0x3de031830583b027ull,	/* fadd r3, r3, 0x3f000000       ; nop */
  0x540030c6bbcc01c0ull,	/* nop                           ; fmul r3, r3, rf7 */
  0x3de030c6bbfc0027ull,	/* nop                           ; mov r3, 0x3f000000 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbec0000ull,	/* nop                           ; mov tmut, r3 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3de031833883e546ull,	/* add r3, rf21, 6               ; nop */
  0x3c003183788330c0ull,	/* min r3, r3, rf3               ; nop */
  0x3c0031833881e140ull,	/* add r3, rf5, r3               ; nop */
  0x3c003183fc803000ull,	/* itof r3, r3                   ; nop */
  0x3de031830583b027ull,	/* fadd r3, r3, 0x3f000000       ; nop */
  0x540030c6bbcc01c0ull,	/* nop                           ; fmul r3, r3, rf7 */
  0x3de030c6bbfc0027ull,	/* nop                           ; mov r3, 0x3f000000 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbec0000ull,	/* nop                           ; mov tmut, r3 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3de031833883e547ull,	/* add r3, rf21, 7               ; nop */
  0x3c003183788330c0ull,	/* min r3, r3, rf3               ; nop */
  0x3c0031833881e140ull,	/* add r3, rf5, r3               ; nop */
  0x3c003183fc803000ull,	/* itof r3, r3                   ; nop */
  0x3de031830583b027ull,	/* fadd r3, r3, 0x3f000000       ; nop */
  0x540030c6bbcc01c0ull,	/* nop                           ; fmul r3, r3, rf7 */
  0x3de030c6bbfc0027ull,	/* nop                           ; mov r3, 0x3f000000 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbec0000ull,	/* nop                           ; mov tmut, r3 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3c87b186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf30 */
  0x3c87f186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf31 */
  0x3c883186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf32 */
  0x3c887186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf33 */
  0x3c88b186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf34 */
  0x3c88f186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf35 */
  0x3c893186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf36 */
  0x3c897186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf37 */
  0x3d84b186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf18 */
  0x3d84b186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf18 */
  0x3d84b186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf18 */
  0x3d84b186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf18 */
  0x3de031833883e548ull,	/* add r3, rf21, 8               ; nop */
  0x3c003183788330c0ull,	/* min r3, r3, rf3               ; nop */
  0x3c0031833881e140ull,	/* add r3, rf5, r3               ; nop */
  0x3c003183fc803000ull,	/* itof r3, r3                   ; nop */
  0x3de031830583b027ull,	/* fadd r3, r3, 0x3f000000       ; nop */
  0x540030c6bbcc01c0ull,	/* nop                           ; fmul r3, r3, rf7 */
  0x3de030c6bbfc0027ull,	/* nop                           ; mov r3, 0x3f000000 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbec0000ull,	/* nop                           ; mov tmut, r3 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3de031833883e549ull,	/* add r3, rf21, 9               ; nop */
  0x3c003183788330c0ull,	/* min r3, r3, rf3               ; nop */
  0x3c0031833881e140ull,	/* add r3, rf5, r3               ; nop */
  0x3c003183fc803000ull,	/* itof r3, r3                   ; nop */
  0x3de031830583b027ull,	/* fadd r3, r3, 0x3f000000       ; nop */
  0x540030c6bbcc01c0ull,	/* nop                           ; fmul r3, r3, rf7 */
  0x3de030c6bbfc0027ull,	/* nop                           ; mov r3, 0x3f000000 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbec0000ull,	/* nop                           ; mov tmut, r3 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3de031833883e54aull,	/* add r3, rf21, 10              ; nop */
  0x3c003183788330c0ull,	/* min r3, r3, rf3               ; nop */
  0x3c0031833881e140ull,	/* add r3, rf5, r3               ; nop */
  0x3c003183fc803000ull,	/* itof r3, r3                   ; nop */
  0x3de031830583b027ull,	/* fadd r3, r3, 0x3f000000       ; nop */
  0x540030c6bbcc01c0ull,	/* nop                           ; fmul r3, r3, rf7 */
  0x3de030c6bbfc0027ull,	/* nop                           ; mov r3, 0x3f000000 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbec0000ull,	/* nop                           ; mov tmut, r3 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3de031833883e54bull,	/* add r3, rf21, 11              ; nop */
  0x3c003183788330c0ull,	/* min r3, r3, rf3               ; nop */
  0x3c0031833881e140ull,	/* add r3, rf5, r3               ; nop */
  0x3c003183fc803000ull,	/* itof r3, r3                   ; nop */
  0x3de031830583b027ull,	/* fadd r3, r3, 0x3f000000       ; nop */
  0x540030c6bbcc01c0ull,	/* nop                           ; fmul r3, r3, rf7 */
  0x3de030c6bbfc0027ull,	/* nop                           ; mov r3, 0x3f000000 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbec0000ull,	/* nop                           ; mov tmut, r3 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3c87b186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf30 */
  0x3c87f186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf31 */
  0x3c883186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf32 */
  0x3c887186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf33 */
  0x3c88b186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf34 */
  0x3c88f186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf35 */
  0x3c893186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf36 */
  0x3c897186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf37 */
  0x3d84b186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf18 */
  0x3d84b186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf18 */
  0x3d84b186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf18 */
  0x3d84b186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf18 */
  0x3de031833883e54cull,	/* add r3, rf21, 12              ; nop */
  0x3c003183788330c0ull,	/* min r3, r3, rf3               ; nop */
  0x3c0031833881e140ull,	/* add r3, rf5, r3               ; nop */
  0x3c003183fc803000ull,	/* itof r3, r3                   ; nop */
  0x3de031830583b027ull,	/* fadd r3, r3, 0x3f000000       ; nop */
  0x540030c6bbcc01c0ull,	/* nop                           ; fmul r3, r3, rf7 */
  0x3de030c6bbfc0027ull,	/* nop                           ; mov r3, 0x3f000000 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbec0000ull,	/* nop                           ; mov tmut, r3 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3de031833883e54dull,	/* add r3, rf21, 13              ; nop */
  0x3c003183788330c0ull,	/* min r3, r3, rf3               ; nop */
  0x3c0031833881e140ull,	/* add r3, rf5, r3               ; nop */
  0x3c003183fc803000ull,	/* itof r3, r3                   ; nop */
  0x3de031830583b027ull,	/* fadd r3, r3, 0x3f000000       ; nop */
  0x540030c6bbcc01c0ull,	/* nop                           ; fmul r3, r3, rf7 */
  0x3de030c6bbfc0027ull,	/* nop                           ; mov r3, 0x3f000000 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbec0000ull,	/* nop                           ; mov tmut, r3 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3de031833883e54eull,	/* add r3, rf21, 14              ; nop */
  0x3c003183788330c0ull,	/* min r3, r3, rf3               ; nop */
  0x3c0031833881e140ull,	/* add r3, rf5, r3               ; nop */
  0x3c003183fc803000ull,	/* itof r3, r3                   ; nop */
  0x3de031830583b027ull,	/* fadd r3, r3, 0x3f000000       ; nop */
  0x540030c6bbcc01c0ull,	/* nop                           ; fmul r3, r3, rf7 */
  0x3de030c6bbfc0027ull,	/* nop                           ; mov r3, 0x3f000000 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbec0000ull,	/* nop                           ; mov tmut, r3 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3de031833883e54full,	/* add r3, rf21, 15              ; nop */
  0x3c003183788330c0ull,	/* min r3, r3, rf3               ; nop */
  0x3c0031833881e140ull,	/* add r3, rf5, r3               ; nop */
  0x3c003183fc803000ull,	/* itof r3, r3                   ; nop */
  0x3de031830583b027ull,	/* fadd r3, r3, 0x3f000000       ; nop */
  0x540030c6bbcc01c0ull,	/* nop                           ; fmul r3, r3, rf7 */
  0x3de030c6bbfc0027ull,	/* nop                           ; mov r3, 0x3f000000 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbec0000ull,	/* nop                           ; mov tmut, r3 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3c87b186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf30 */
  0x3c87f186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf31 */
  0x3c883186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf32 */
  0x3c887186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf33 */
  0x3c88b186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf34 */
  0x3c88f186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf35 */
  0x3c893186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf36 */
  0x3c897186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf37 */
  0x3d84b186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf18 */
  0x3d84b186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf18 */
  0x3d84b186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf18 */
  0x3d84b186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf18 */
  0x3c203186bb800000ull,	/* nop                           ; nop                         ; thrsw */
  0x3c003186bb800000ull,	/* nop                           ; nop */
  0x3c003186bb800000ull,	/* nop                           ; nop */
};
static const uint64_t scale_diag_quad[] = {
  0x3d807186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf1 */
  0x3d80f186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf3 */
  0x3d813186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf4 */
  0x3d817186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf5 */
  0x3d81b186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf6 */
  0x3d81f186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf7 */
  0x3d823186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf8 */
  0x3d827186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf9 */
  0x3d82b186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf10 */
  0x3d82f186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf11 */
  0x3d833186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf12 */
  0x3d837186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf13 */
  0x3d83b186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf14 */
  0x3d83f186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf15 */
  0x3d843186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf16 */
  0x3d847186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf17 */
  0x3c003186bb800000ull,	/* nop                           ; nop */
  0x3de031807c83e010ull,	/* shl r0, rf0, -16              ; nop */
  0x3de031807d83800eull,	/* shr r0, r0, 14                ; nop */
  0x3c003181bb802000ull,	/* eidx r1                       ; nop */
  0x3de03182b5839003ull,	/* and r2, r1, 3                 ; nop */
  0x3c00318038810000ull,	/* add r0, r0, r2                ; nop */
  0x3c00318078830040ull,	/* min r0, r0, rf1               ; nop */
  0x3de031817d839002ull,	/* shr r1, r1, 2                 ; nop */
  0x3de031837d83e010ull,	/* shr r3, rf0, -16              ; nop */
  0x3de031837c83b004ull,	/* shl r3, r3, 4                 ; nop */
  0x3c0021953880b000ull,	/* add rf21, r3, r1              ; nop */
  0x3c00318238806100ull,	/* add r2, rf4, r0               ; nop */
  0x3c003182fc802000ull,	/* itof r2, r2                   ; nop */
  0x3de031820583a027ull,	/* fadd r2, r2, 0x3f000000       ; nop */
  0x540014c6bbc80180ull,	/* nop                           ; fmul rf19, r2, rf6 */
  0x3de031833883e540ull,	/* add r3, rf21, 0               ; nop */
  0x3c003183788330c0ull,	/* min r3, r3, rf3               ; nop */
  0x3c0031833881e140ull,	/* add r3, rf5, r3               ; nop */
  0x3c003183fc803000ull,	/* itof r3, r3                   ; nop */
  0x3de031830583b027ull,	/* fadd r3, r3, 0x3f000000       ; nop */
  0x540030c6bbcc01c0ull,	/* nop                           ; fmul r3, r3, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbec0000ull,	/* nop                           ; mov tmut, r3 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3de031833883e544ull,	/* add r3, rf21, 4               ; nop */
  0x3c003183788330c0ull,	/* min r3, r3, rf3               ; nop */
  0x3c0031833881e140ull,	/* add r3, rf5, r3               ; nop */
  0x3c003183fc803000ull,	/* itof r3, r3                   ; nop */
  0x3de031830583b027ull,	/* fadd r3, r3, 0x3f000000       ; nop */
  0x540030c6bbcc01c0ull,	/* nop                           ; fmul r3, r3, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbec0000ull,	/* nop                           ; mov tmut, r3 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3de031833883e548ull,	/* add r3, rf21, 8               ; nop */
  0x3c003183788330c0ull,	/* min r3, r3, rf3               ; nop */
  0x3c0031833881e140ull,	/* add r3, rf5, r3               ; nop */
  0x3c003183fc803000ull,	/* itof r3, r3                   ; nop */
  0x3de031830583b027ull,	/* fadd r3, r3, 0x3f000000       ; nop */
  0x540030c6bbcc01c0ull,	/* nop                           ; fmul r3, r3, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbec0000ull,	/* nop                           ; mov tmut, r3 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3de031833883e54cull,	/* add r3, rf21, 12              ; nop */
  0x3c003183788330c0ull,	/* min r3, r3, rf3               ; nop */
  0x3c0031833881e140ull,	/* add r3, rf5, r3               ; nop */
  0x3c003183fc803000ull,	/* itof r3, r3                   ; nop */
  0x3de031830583b027ull,	/* fadd r3, r3, 0x3f000000       ; nop */
  0x540030c6bbcc01c0ull,	/* nop                           ; fmul r3, r3, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbec0000ull,	/* nop                           ; mov tmut, r3 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3c87b186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf30 */
  0x3c87f186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf31 */
  0x3c883186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf32 */
  0x3c887186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf33 */
  0x3c88b186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf34 */
  0x3c88f186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf35 */
  0x3c893186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf36 */
  0x3c897186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf37 */
  0x3d84b186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf18 */
  0x3d84b186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf18 */
  0x3d84b186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf18 */
  0x3d84b186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf18 */
  0x3c203186bb800000ull,	/* nop                           ; nop                         ; thrsw */
  0x3c003186bb800000ull,	/* nop                           ; nop */
  0x3c003186bb800000ull,	/* nop                           ; nop */
};
static const uint64_t scale_diag_out32[] = {
  0x3d807186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf1 */
  0x3d80f186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf3 */
  0x3d813186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf4 */
  0x3d817186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf5 */
  0x3d81b186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf6 */
  0x3d81f186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf7 */
  0x3d823186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf8 */
  0x3d827186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf9 */
  0x3d82b186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf10 */
  0x3d82f186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf11 */
  0x3d833186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf12 */
  0x3d837186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf13 */
  0x3d83b186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf14 */
  0x3d83f186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf15 */
  0x3d843186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf16 */
  0x3d847186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf17 */
  0x3c003186bb800000ull,	/* nop                           ; nop */
  0x3de031807c83e010ull,	/* shl r0, rf0, -16              ; nop */
  0x3de031807d83800cull,	/* shr r0, r0, 12                ; nop */
  0x3c003181bb802000ull,	/* eidx r1                       ; nop */
  0x3c00318038808000ull,	/* add r0, r0, r1                ; nop */
  0x3c00318078830040ull,	/* min r0, r0, rf1               ; nop */
  0x3de031817d83e010ull,	/* shr r1, rf0, -16              ; nop */
  0x3de021957c839004ull,	/* shl rf21, r1, 4               ; nop */
  0x3c00318238806100ull,	/* add r2, rf4, r0               ; nop */
  0x3c003182fc802000ull,	/* itof r2, r2                   ; nop */
  0x3de031820583a027ull,	/* fadd r2, r2, 0x3f000000       ; nop */
  0x540014c6bbc80180ull,	/* nop                           ; fmul rf19, r2, rf6 */
  0x3de031833883e540ull,	/* add r3, rf21, 0               ; nop */
  0x3c003183788330c0ull,	/* min r3, r3, rf3               ; nop */
  0x3c0031833881e140ull,	/* add r3, rf5, r3               ; nop */
  0x3c003183fc803000ull,	/* itof r3, r3                   ; nop */
  0x3de031830583b027ull,	/* fadd r3, r3, 0x3f000000       ; nop */
  0x540030c6bbcc01c0ull,	/* nop                           ; fmul r3, r3, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbec0000ull,	/* nop                           ; mov tmut, r3 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3de031833883e541ull,	/* add r3, rf21, 1               ; nop */
  0x3c003183788330c0ull,	/* min r3, r3, rf3               ; nop */
  0x3c0031833881e140ull,	/* add r3, rf5, r3               ; nop */
  0x3c003183fc803000ull,	/* itof r3, r3                   ; nop */
  0x3de031830583b027ull,	/* fadd r3, r3, 0x3f000000       ; nop */
  0x540030c6bbcc01c0ull,	/* nop                           ; fmul r3, r3, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbec0000ull,	/* nop                           ; mov tmut, r3 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3de031833883e542ull,	/* add r3, rf21, 2               ; nop */
  0x3c003183788330c0ull,	/* min r3, r3, rf3               ; nop */
  0x3c0031833881e140ull,	/* add r3, rf5, r3               ; nop */
  0x3c003183fc803000ull,	/* itof r3, r3                   ; nop */
  0x3de031830583b027ull,	/* fadd r3, r3, 0x3f000000       ; nop */
  0x540030c6bbcc01c0ull,	/* nop                           ; fmul r3, r3, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbec0000ull,	/* nop                           ; mov tmut, r3 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3de031833883e543ull,	/* add r3, rf21, 3               ; nop */
  0x3c003183788330c0ull,	/* min r3, r3, rf3               ; nop */
  0x3c0031833881e140ull,	/* add r3, rf5, r3               ; nop */
  0x3c003183fc803000ull,	/* itof r3, r3                   ; nop */
  0x3de031830583b027ull,	/* fadd r3, r3, 0x3f000000       ; nop */
  0x540030c6bbcc01c0ull,	/* nop                           ; fmul r3, r3, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbec0000ull,	/* nop                           ; mov tmut, r3 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3c87b186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf30 */
  0x3c87f186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf31 */
  0x3c883186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf32 */
  0x3c887186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf33 */
  0x3c88b186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf34 */
  0x3c88f186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf35 */
  0x3c893186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf36 */
  0x3c897186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf37 */
  0x3c87b186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf30 */
  0x3c87f186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf31 */
  0x3c883186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf32 */
  0x3c887186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf33 */
  0x3c88b186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf34 */
  0x3c88f186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf35 */
  0x3c893186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf36 */
  0x3c897186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf37 */
  0x3d84b186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf18 */
  0x3d84b186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf18 */
  0x3d84b186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf18 */
  0x3d84b186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf18 */
  0x3de031833883e544ull,	/* add r3, rf21, 4               ; nop */
  0x3c003183788330c0ull,	/* min r3, r3, rf3               ; nop */
  0x3c0031833881e140ull,	/* add r3, rf5, r3               ; nop */
  0x3c003183fc803000ull,	/* itof r3, r3                   ; nop */
  0x3de031830583b027ull,	/* fadd r3, r3, 0x3f000000       ; nop */
  0x540030c6bbcc01c0ull,	/* nop                           ; fmul r3, r3, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbec0000ull,	/* nop                           ; mov tmut, r3 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3de031833883e545ull,	/* add r3, rf21, 5               ; nop */
  0x3c003183788330c0ull,	/* min r3, r3, rf3               ; nop */
  0x3c0031833881e140ull,	/* add r3, rf5, r3               ; nop */
  0x3c003183fc803000ull,	/* itof r3, r3                   ; nop */
  0x3de031830583b027ull,	/* fadd r3, r3, 0x3f000000       ; nop */
  0x540030c6bbcc01c0ull,	/* nop                           ; fmul r3, r3, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbec0000ull,	/* nop                           ; mov tmut, r3 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3de031833883e546ull,	/* add r3, rf21, 6               ; nop */
  0x3c003183788330c0ull,	/* min r3, r3, rf3               ; nop */
  0x3c0031833881e140ull,	/* add r3, rf5, r3               ; nop */
  0x3c003183fc803000ull,	/* itof r3, r3                   ; nop */
  0x3de031830583b027ull,	/* fadd r3, r3, 0x3f000000       ; nop */
  0x540030c6bbcc01c0ull,	/* nop                           ; fmul r3, r3, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbec0000ull,	/* nop                           ; mov tmut, r3 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3de031833883e547ull,	/* add r3, rf21, 7               ; nop */
  0x3c003183788330c0ull,	/* min r3, r3, rf3               ; nop */
  0x3c0031833881e140ull,	/* add r3, rf5, r3               ; nop */
  0x3c003183fc803000ull,	/* itof r3, r3                   ; nop */
  0x3de031830583b027ull,	/* fadd r3, r3, 0x3f000000       ; nop */
  0x540030c6bbcc01c0ull,	/* nop                           ; fmul r3, r3, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbec0000ull,	/* nop                           ; mov tmut, r3 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3c87b186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf30 */
  0x3c87f186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf31 */
  0x3c883186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf32 */
  0x3c887186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf33 */
  0x3c88b186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf34 */
  0x3c88f186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf35 */
  0x3c893186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf36 */
  0x3c897186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf37 */
  0x3c87b186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf30 */
  0x3c87f186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf31 */
  0x3c883186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf32 */
  0x3c887186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf33 */
  0x3c88b186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf34 */
  0x3c88f186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf35 */
  0x3c893186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf36 */
  0x3c897186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf37 */
  0x3d84b186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf18 */
  0x3d84b186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf18 */
  0x3d84b186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf18 */
  0x3d84b186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf18 */
  0x3de031833883e548ull,	/* add r3, rf21, 8               ; nop */
  0x3c003183788330c0ull,	/* min r3, r3, rf3               ; nop */
  0x3c0031833881e140ull,	/* add r3, rf5, r3               ; nop */
  0x3c003183fc803000ull,	/* itof r3, r3                   ; nop */
  0x3de031830583b027ull,	/* fadd r3, r3, 0x3f000000       ; nop */
  0x540030c6bbcc01c0ull,	/* nop                           ; fmul r3, r3, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbec0000ull,	/* nop                           ; mov tmut, r3 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3de031833883e549ull,	/* add r3, rf21, 9               ; nop */
  0x3c003183788330c0ull,	/* min r3, r3, rf3               ; nop */
  0x3c0031833881e140ull,	/* add r3, rf5, r3               ; nop */
  0x3c003183fc803000ull,	/* itof r3, r3                   ; nop */
  0x3de031830583b027ull,	/* fadd r3, r3, 0x3f000000       ; nop */
  0x540030c6bbcc01c0ull,	/* nop                           ; fmul r3, r3, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbec0000ull,	/* nop                           ; mov tmut, r3 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3de031833883e54aull,	/* add r3, rf21, 10              ; nop */
  0x3c003183788330c0ull,	/* min r3, r3, rf3               ; nop */
  0x3c0031833881e140ull,	/* add r3, rf5, r3               ; nop */
  0x3c003183fc803000ull,	/* itof r3, r3                   ; nop */
  0x3de031830583b027ull,	/* fadd r3, r3, 0x3f000000       ; nop */
  0x540030c6bbcc01c0ull,	/* nop                           ; fmul r3, r3, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbec0000ull,	/* nop                           ; mov tmut, r3 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3de031833883e54bull,	/* add r3, rf21, 11              ; nop */
  0x3c003183788330c0ull,	/* min r3, r3, rf3               ; nop */
  0x3c0031833881e140ull,	/* add r3, rf5, r3               ; nop */
  0x3c003183fc803000ull,	/* itof r3, r3                   ; nop */
  0x3de031830583b027ull,	/* fadd r3, r3, 0x3f000000       ; nop */
  0x540030c6bbcc01c0ull,	/* nop                           ; fmul r3, r3, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbec0000ull,	/* nop                           ; mov tmut, r3 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3c87b186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf30 */
  0x3c87f186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf31 */
  0x3c883186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf32 */
  0x3c887186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf33 */
  0x3c88b186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf34 */
  0x3c88f186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf35 */
  0x3c893186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf36 */
  0x3c897186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf37 */
  0x3c87b186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf30 */
  0x3c87f186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf31 */
  0x3c883186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf32 */
  0x3c887186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf33 */
  0x3c88b186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf34 */
  0x3c88f186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf35 */
  0x3c893186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf36 */
  0x3c897186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf37 */
  0x3d84b186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf18 */
  0x3d84b186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf18 */
  0x3d84b186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf18 */
  0x3d84b186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf18 */
  0x3de031833883e54cull,	/* add r3, rf21, 12              ; nop */
  0x3c003183788330c0ull,	/* min r3, r3, rf3               ; nop */
  0x3c0031833881e140ull,	/* add r3, rf5, r3               ; nop */
  0x3c003183fc803000ull,	/* itof r3, r3                   ; nop */
  0x3de031830583b027ull,	/* fadd r3, r3, 0x3f000000       ; nop */
  0x540030c6bbcc01c0ull,	/* nop                           ; fmul r3, r3, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbec0000ull,	/* nop                           ; mov tmut, r3 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3de031833883e54dull,	/* add r3, rf21, 13              ; nop */
  0x3c003183788330c0ull,	/* min r3, r3, rf3               ; nop */
  0x3c0031833881e140ull,	/* add r3, rf5, r3               ; nop */
  0x3c003183fc803000ull,	/* itof r3, r3                   ; nop */
  0x3de031830583b027ull,	/* fadd r3, r3, 0x3f000000       ; nop */
  0x540030c6bbcc01c0ull,	/* nop                           ; fmul r3, r3, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbec0000ull,	/* nop                           ; mov tmut, r3 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3de031833883e54eull,	/* add r3, rf21, 14              ; nop */
  0x3c003183788330c0ull,	/* min r3, r3, rf3               ; nop */
  0x3c0031833881e140ull,	/* add r3, rf5, r3               ; nop */
  0x3c003183fc803000ull,	/* itof r3, r3                   ; nop */
  0x3de031830583b027ull,	/* fadd r3, r3, 0x3f000000       ; nop */
  0x540030c6bbcc01c0ull,	/* nop                           ; fmul r3, r3, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbec0000ull,	/* nop                           ; mov tmut, r3 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3de031833883e54full,	/* add r3, rf21, 15              ; nop */
  0x3c003183788330c0ull,	/* min r3, r3, rf3               ; nop */
  0x3c0031833881e140ull,	/* add r3, rf5, r3               ; nop */
  0x3c003183fc803000ull,	/* itof r3, r3                   ; nop */
  0x3de031830583b027ull,	/* fadd r3, r3, 0x3f000000       ; nop */
  0x540030c6bbcc01c0ull,	/* nop                           ; fmul r3, r3, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbec0000ull,	/* nop                           ; mov tmut, r3 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3c87b186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf30 */
  0x3c87f186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf31 */
  0x3c883186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf32 */
  0x3c887186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf33 */
  0x3c88b186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf34 */
  0x3c88f186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf35 */
  0x3c893186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf36 */
  0x3c897186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf37 */
  0x3c87b186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf30 */
  0x3c87f186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf31 */
  0x3c883186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf32 */
  0x3c887186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf33 */
  0x3c88b186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf34 */
  0x3c88f186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf35 */
  0x3c893186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf36 */
  0x3c897186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf37 */
  0x3d84b186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf18 */
  0x3d84b186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf18 */
  0x3d84b186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf18 */
  0x3d84b186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf18 */
  0x3c203186bb800000ull,	/* nop                           ; nop                         ; thrsw */
  0x3c003186bb800000ull,	/* nop                           ; nop */
  0x3c003186bb800000ull,	/* nop                           ; nop */
};
static const uint64_t scale_diag_one[] = {
  0x3d807186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf1 */
  0x3d80f186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf3 */
  0x3d813186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf4 */
  0x3d817186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf5 */
  0x3d81b186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf6 */
  0x3d81f186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf7 */
  0x3d823186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf8 */
  0x3d827186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf9 */
  0x3d82b186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf10 */
  0x3d82f186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf11 */
  0x3d833186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf12 */
  0x3d837186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf13 */
  0x3d83b186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf14 */
  0x3d83f186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf15 */
  0x3d843186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf16 */
  0x3d847186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf17 */
  0x3c003186bb800000ull,	/* nop                           ; nop */
  0x3de031807c83e010ull,	/* shl r0, rf0, -16              ; nop */
  0x3de031807d83800cull,	/* shr r0, r0, 12                ; nop */
  0x3c003181bb802000ull,	/* eidx r1                       ; nop */
  0x3c00318038808000ull,	/* add r0, r0, r1                ; nop */
  0x3c00318078830040ull,	/* min r0, r0, rf1               ; nop */
  0x3de031817d83e010ull,	/* shr r1, rf0, -16              ; nop */
  0x3de021957c839004ull,	/* shl rf21, r1, 4               ; nop */
  0x3c00318238806100ull,	/* add r2, rf4, r0               ; nop */
  0x3c003182fc802000ull,	/* itof r2, r2                   ; nop */
  0x3de031820583a027ull,	/* fadd r2, r2, 0x3f000000       ; nop */
  0x540014c6bbc80180ull,	/* nop                           ; fmul rf19, r2, rf6 */
  0x3de031833883e540ull,	/* add r3, rf21, 0               ; nop */
  0x3c003183788330c0ull,	/* min r3, r3, rf3               ; nop */
  0x3c0031833881e140ull,	/* add r3, rf5, r3               ; nop */
  0x3c003183fc803000ull,	/* itof r3, r3                   ; nop */
  0x3de031830583b027ull,	/* fadd r3, r3, 0x3f000000       ; nop */
  0x540030c6bbcc01c0ull,	/* nop                           ; fmul r3, r3, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbec0000ull,	/* nop                           ; mov tmut, r3 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3c87b186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf30 */
  0x3c87f186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf31 */
  0x3d84b186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf18 */
  0x3de031833883e541ull,	/* add r3, rf21, 1               ; nop */
  0x3c003183788330c0ull,	/* min r3, r3, rf3               ; nop */
  0x3c0031833881e140ull,	/* add r3, rf5, r3               ; nop */
  0x3c003183fc803000ull,	/* itof r3, r3                   ; nop */
  0x3de031830583b027ull,	/* fadd r3, r3, 0x3f000000       ; nop */
  0x540030c6bbcc01c0ull,	/* nop                           ; fmul r3, r3, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbec0000ull,	/* nop                           ; mov tmut, r3 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3c87b186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf30 */
  0x3c87f186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf31 */
  0x3d84b186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf18 */
  0x3de031833883e542ull,	/* add r3, rf21, 2               ; nop */
  0x3c003183788330c0ull,	/* min r3, r3, rf3               ; nop */
  0x3c0031833881e140ull,	/* add r3, rf5, r3               ; nop */
  0x3c003183fc803000ull,	/* itof r3, r3                   ; nop */
  0x3de031830583b027ull,	/* fadd r3, r3, 0x3f000000       ; nop */
  0x540030c6bbcc01c0ull,	/* nop                           ; fmul r3, r3, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbec0000ull,	/* nop                           ; mov tmut, r3 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3c87b186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf30 */
  0x3c87f186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf31 */
  0x3d84b186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf18 */
  0x3de031833883e543ull,	/* add r3, rf21, 3               ; nop */
  0x3c003183788330c0ull,	/* min r3, r3, rf3               ; nop */
  0x3c0031833881e140ull,	/* add r3, rf5, r3               ; nop */
  0x3c003183fc803000ull,	/* itof r3, r3                   ; nop */
  0x3de031830583b027ull,	/* fadd r3, r3, 0x3f000000       ; nop */
  0x540030c6bbcc01c0ull,	/* nop                           ; fmul r3, r3, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbec0000ull,	/* nop                           ; mov tmut, r3 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3c87b186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf30 */
  0x3c87f186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf31 */
  0x3d84b186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf18 */
  0x3de031833883e544ull,	/* add r3, rf21, 4               ; nop */
  0x3c003183788330c0ull,	/* min r3, r3, rf3               ; nop */
  0x3c0031833881e140ull,	/* add r3, rf5, r3               ; nop */
  0x3c003183fc803000ull,	/* itof r3, r3                   ; nop */
  0x3de031830583b027ull,	/* fadd r3, r3, 0x3f000000       ; nop */
  0x540030c6bbcc01c0ull,	/* nop                           ; fmul r3, r3, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbec0000ull,	/* nop                           ; mov tmut, r3 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3c87b186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf30 */
  0x3c87f186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf31 */
  0x3d84b186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf18 */
  0x3de031833883e545ull,	/* add r3, rf21, 5               ; nop */
  0x3c003183788330c0ull,	/* min r3, r3, rf3               ; nop */
  0x3c0031833881e140ull,	/* add r3, rf5, r3               ; nop */
  0x3c003183fc803000ull,	/* itof r3, r3                   ; nop */
  0x3de031830583b027ull,	/* fadd r3, r3, 0x3f000000       ; nop */
  0x540030c6bbcc01c0ull,	/* nop                           ; fmul r3, r3, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbec0000ull,	/* nop                           ; mov tmut, r3 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3c87b186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf30 */
  0x3c87f186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf31 */
  0x3d84b186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf18 */
  0x3de031833883e546ull,	/* add r3, rf21, 6               ; nop */
  0x3c003183788330c0ull,	/* min r3, r3, rf3               ; nop */
  0x3c0031833881e140ull,	/* add r3, rf5, r3               ; nop */
  0x3c003183fc803000ull,	/* itof r3, r3                   ; nop */
  0x3de031830583b027ull,	/* fadd r3, r3, 0x3f000000       ; nop */
  0x540030c6bbcc01c0ull,	/* nop                           ; fmul r3, r3, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbec0000ull,	/* nop                           ; mov tmut, r3 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3c87b186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf30 */
  0x3c87f186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf31 */
  0x3d84b186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf18 */
  0x3de031833883e547ull,	/* add r3, rf21, 7               ; nop */
  0x3c003183788330c0ull,	/* min r3, r3, rf3               ; nop */
  0x3c0031833881e140ull,	/* add r3, rf5, r3               ; nop */
  0x3c003183fc803000ull,	/* itof r3, r3                   ; nop */
  0x3de031830583b027ull,	/* fadd r3, r3, 0x3f000000       ; nop */
  0x540030c6bbcc01c0ull,	/* nop                           ; fmul r3, r3, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbec0000ull,	/* nop                           ; mov tmut, r3 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3c87b186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf30 */
  0x3c87f186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf31 */
  0x3d84b186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf18 */
  0x3de031833883e548ull,	/* add r3, rf21, 8               ; nop */
  0x3c003183788330c0ull,	/* min r3, r3, rf3               ; nop */
  0x3c0031833881e140ull,	/* add r3, rf5, r3               ; nop */
  0x3c003183fc803000ull,	/* itof r3, r3                   ; nop */
  0x3de031830583b027ull,	/* fadd r3, r3, 0x3f000000       ; nop */
  0x540030c6bbcc01c0ull,	/* nop                           ; fmul r3, r3, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbec0000ull,	/* nop                           ; mov tmut, r3 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3c87b186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf30 */
  0x3c87f186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf31 */
  0x3d84b186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf18 */
  0x3de031833883e549ull,	/* add r3, rf21, 9               ; nop */
  0x3c003183788330c0ull,	/* min r3, r3, rf3               ; nop */
  0x3c0031833881e140ull,	/* add r3, rf5, r3               ; nop */
  0x3c003183fc803000ull,	/* itof r3, r3                   ; nop */
  0x3de031830583b027ull,	/* fadd r3, r3, 0x3f000000       ; nop */
  0x540030c6bbcc01c0ull,	/* nop                           ; fmul r3, r3, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbec0000ull,	/* nop                           ; mov tmut, r3 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3c87b186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf30 */
  0x3c87f186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf31 */
  0x3d84b186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf18 */
  0x3de031833883e54aull,	/* add r3, rf21, 10              ; nop */
  0x3c003183788330c0ull,	/* min r3, r3, rf3               ; nop */
  0x3c0031833881e140ull,	/* add r3, rf5, r3               ; nop */
  0x3c003183fc803000ull,	/* itof r3, r3                   ; nop */
  0x3de031830583b027ull,	/* fadd r3, r3, 0x3f000000       ; nop */
  0x540030c6bbcc01c0ull,	/* nop                           ; fmul r3, r3, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbec0000ull,	/* nop                           ; mov tmut, r3 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3c87b186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf30 */
  0x3c87f186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf31 */
  0x3d84b186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf18 */
  0x3de031833883e54bull,	/* add r3, rf21, 11              ; nop */
  0x3c003183788330c0ull,	/* min r3, r3, rf3               ; nop */
  0x3c0031833881e140ull,	/* add r3, rf5, r3               ; nop */
  0x3c003183fc803000ull,	/* itof r3, r3                   ; nop */
  0x3de031830583b027ull,	/* fadd r3, r3, 0x3f000000       ; nop */
  0x540030c6bbcc01c0ull,	/* nop                           ; fmul r3, r3, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbec0000ull,	/* nop                           ; mov tmut, r3 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3c87b186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf30 */
  0x3c87f186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf31 */
  0x3d84b186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf18 */
  0x3de031833883e54cull,	/* add r3, rf21, 12              ; nop */
  0x3c003183788330c0ull,	/* min r3, r3, rf3               ; nop */
  0x3c0031833881e140ull,	/* add r3, rf5, r3               ; nop */
  0x3c003183fc803000ull,	/* itof r3, r3                   ; nop */
  0x3de031830583b027ull,	/* fadd r3, r3, 0x3f000000       ; nop */
  0x540030c6bbcc01c0ull,	/* nop                           ; fmul r3, r3, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbec0000ull,	/* nop                           ; mov tmut, r3 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3c87b186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf30 */
  0x3c87f186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf31 */
  0x3d84b186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf18 */
  0x3de031833883e54dull,	/* add r3, rf21, 13              ; nop */
  0x3c003183788330c0ull,	/* min r3, r3, rf3               ; nop */
  0x3c0031833881e140ull,	/* add r3, rf5, r3               ; nop */
  0x3c003183fc803000ull,	/* itof r3, r3                   ; nop */
  0x3de031830583b027ull,	/* fadd r3, r3, 0x3f000000       ; nop */
  0x540030c6bbcc01c0ull,	/* nop                           ; fmul r3, r3, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbec0000ull,	/* nop                           ; mov tmut, r3 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3c87b186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf30 */
  0x3c87f186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf31 */
  0x3d84b186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf18 */
  0x3de031833883e54eull,	/* add r3, rf21, 14              ; nop */
  0x3c003183788330c0ull,	/* min r3, r3, rf3               ; nop */
  0x3c0031833881e140ull,	/* add r3, rf5, r3               ; nop */
  0x3c003183fc803000ull,	/* itof r3, r3                   ; nop */
  0x3de031830583b027ull,	/* fadd r3, r3, 0x3f000000       ; nop */
  0x540030c6bbcc01c0ull,	/* nop                           ; fmul r3, r3, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbec0000ull,	/* nop                           ; mov tmut, r3 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3c87b186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf30 */
  0x3c87f186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf31 */
  0x3d84b186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf18 */
  0x3de031833883e54full,	/* add r3, rf21, 15              ; nop */
  0x3c003183788330c0ull,	/* min r3, r3, rf3               ; nop */
  0x3c0031833881e140ull,	/* add r3, rf5, r3               ; nop */
  0x3c003183fc803000ull,	/* itof r3, r3                   ; nop */
  0x3de031830583b027ull,	/* fadd r3, r3, 0x3f000000       ; nop */
  0x540030c6bbcc01c0ull,	/* nop                           ; fmul r3, r3, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbec0000ull,	/* nop                           ; mov tmut, r3 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3c87b186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf30 */
  0x3c87f186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf31 */
  0x3d84b186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf18 */
  0x3c203186bb800000ull,	/* nop                           ; nop                         ; thrsw */
  0x3c003186bb800000ull,	/* nop                           ; nop */
  0x3c003186bb800000ull,	/* nop                           ; nop */
};
static const uint64_t scale_tidx[] = {
  0x3d807186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf1 */
  0x3d80f186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf3 */
  0x3c003186bb800000ull,	/* nop                           ; nop */
  0x3de031807d83e010ull,	/* shr r0, rf0, -16              ; nop */
  0x0c003006bbc00040ull,	/* nop                           ; umul24 r0, r0, rf1 */
  0x3de031817c83e010ull,	/* shl r1, rf0, -16              ; nop */
  0x3de031817d839010ull,	/* shr r1, r1, -16               ; nop */
  0x3c00318038808000ull,	/* add r0, r0, r1                ; nop */
  0x3de031807c838002ull,	/* shl r0, r0, 2                 ; nop */
  0x3c003180388300c0ull,	/* add r0, r0, rf3               ; nop */
  0x3c003181bb801000ull,	/* tidx r1                       ; nop */
  0x3c0032c6bbe40000ull,	/* nop                           ; mov tmud, r1 */
  0x3c003306bbe00000ull,	/* nop                           ; mov tmua, r0 */
  0x3c003186bb815000ull,	/* tmuwt -                       ; nop */
  0x3c203186bb800000ull,	/* nop                           ; nop                         ; thrsw */
  0x3c003186bb800000ull,	/* nop                           ; nop */
  0x3c003186bb800000ull,	/* nop                           ; nop */
};
static const uint64_t scale_v4_writes16[] = {
  0x3d807186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf1 */
  0x3d80f186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf3 */
  0x3d813186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf4 */
  0x3d817186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf5 */
  0x3d81b186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf6 */
  0x3d81f186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf7 */
  0x3d823186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf8 */
  0x3d827186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf9 */
  0x3d82b186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf10 */
  0x3d82f186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf11 */
  0x3d833186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf12 */
  0x3d837186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf13 */
  0x3d83b186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf14 */
  0x3d83f186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf15 */
  0x3d843186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf16 */
  0x3d847186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf17 */
  0x3c003186bb800000ull,	/* nop                           ; nop */
  0x3de031807c83e010ull,	/* shl r0, rf0, -16              ; nop */
  0x3de031807d83800aull,	/* shr r0, r0, 10                ; nop */
  0x3c003181bb802000ull,	/* eidx r1                       ; nop */
  0x3de031817c839002ull,	/* shl r1, r1, 2                 ; nop */
  0x3c00318038808000ull,	/* add r0, r0, r1                ; nop */
  0x3de031823c83e043ull,	/* sub r2, rf1, 3                ; nop */
  0x3c00219278810000ull,	/* min rf18, r0, r2              ; nop */
  0x3c0031823883e112ull,	/* add r2, rf4, rf18             ; nop */
  0x3c003182fc802000ull,	/* itof r2, r2                   ; nop */
  0x3de031820583a027ull,	/* fadd r2, r2, 0x3f000000       ; nop */
  0x540014c6bbc80180ull,	/* nop                           ; fmul rf19, r2, rf6 */
  0x3c0031823883e112ull,	/* add r2, rf4, rf18             ; nop */
  0x3de031823883a001ull,	/* add r2, r2, 1                 ; nop */
  0x3c003182fc802000ull,	/* itof r2, r2                   ; nop */
  0x3de031820583a027ull,	/* fadd r2, r2, 0x3f000000       ; nop */
  0x54001506bbc80180ull,	/* nop                           ; fmul rf20, r2, rf6 */
  0x3c0031823883e112ull,	/* add r2, rf4, rf18             ; nop */
  0x3de031823883a002ull,	/* add r2, r2, 2                 ; nop */
  0x3c003182fc802000ull,	/* itof r2, r2                   ; nop */
  0x3de031820583a027ull,	/* fadd r2, r2, 0x3f000000       ; nop */
  0x54001546bbc80180ull,	/* nop                           ; fmul rf21, r2, rf6 */
  0x3c0031823883e112ull,	/* add r2, rf4, rf18             ; nop */
  0x3de031823883a003ull,	/* add r2, r2, 3                 ; nop */
  0x3c003182fc802000ull,	/* itof r2, r2                   ; nop */
  0x3de031820583a027ull,	/* fadd r2, r2, 0x3f000000       ; nop */
  0x54001586bbc80180ull,	/* nop                           ; fmul rf22, r2, rf6 */
  0x3c0031807c83e48aull,	/* shl r0, rf18, rf10            ; nop */
  0x3c00219738830200ull,	/* add rf23, r0, rf8             ; nop */
  0x3de031817d83e010ull,	/* shr r1, rf0, -16              ; nop */
  0x3de021987c839004ull,	/* shl rf24, r1, 4               ; nop */
  0x3c0031837883e603ull,	/* min r3, rf24, rf3             ; nop */
  0x0c003006bbcc0240ull,	/* nop                           ; umul24 r0, r3, rf9 */
  0x3c002199388305c0ull,	/* add rf25, r0, rf23            ; nop */
  0x3c00318bb6836440ull,	/* or tmud, rf17, rf17           ; nop */
  0x3c00318bb6836440ull,	/* or tmud, rf17, rf17           ; nop */
  0x3c00318bb6836440ull,	/* or tmud, rf17, rf17           ; nop */
  0x3c00318bb6836440ull,	/* or tmud, rf17, rf17           ; nop */
  0x3c003346bbf80640ull,	/* nop                           ; mov tmuau, rf25 */
  0x3de021983883e601ull,	/* add rf24, rf24, 1             ; nop */
  0x3c0031837883e603ull,	/* min r3, rf24, rf3             ; nop */
  0x0c003006bbcc0240ull,	/* nop                           ; umul24 r0, r3, rf9 */
  0x3c002199388305c0ull,	/* add rf25, r0, rf23            ; nop */
  0x3c00318bb6836440ull,	/* or tmud, rf17, rf17           ; nop */
  0x3c00318bb6836440ull,	/* or tmud, rf17, rf17           ; nop */
  0x3c00318bb6836440ull,	/* or tmud, rf17, rf17           ; nop */
  0x3c00318bb6836440ull,	/* or tmud, rf17, rf17           ; nop */
  0x3c003346bbf80640ull,	/* nop                           ; mov tmuau, rf25 */
  0x3de021983883e601ull,	/* add rf24, rf24, 1             ; nop */
  0x3c0031837883e603ull,	/* min r3, rf24, rf3             ; nop */
  0x0c003006bbcc0240ull,	/* nop                           ; umul24 r0, r3, rf9 */
  0x3c002199388305c0ull,	/* add rf25, r0, rf23            ; nop */
  0x3c00318bb6836440ull,	/* or tmud, rf17, rf17           ; nop */
  0x3c00318bb6836440ull,	/* or tmud, rf17, rf17           ; nop */
  0x3c00318bb6836440ull,	/* or tmud, rf17, rf17           ; nop */
  0x3c00318bb6836440ull,	/* or tmud, rf17, rf17           ; nop */
  0x3c003346bbf80640ull,	/* nop                           ; mov tmuau, rf25 */
  0x3de021983883e601ull,	/* add rf24, rf24, 1             ; nop */
  0x3c0031837883e603ull,	/* min r3, rf24, rf3             ; nop */
  0x0c003006bbcc0240ull,	/* nop                           ; umul24 r0, r3, rf9 */
  0x3c002199388305c0ull,	/* add rf25, r0, rf23            ; nop */
  0x3c00318bb6836440ull,	/* or tmud, rf17, rf17           ; nop */
  0x3c00318bb6836440ull,	/* or tmud, rf17, rf17           ; nop */
  0x3c00318bb6836440ull,	/* or tmud, rf17, rf17           ; nop */
  0x3c00318bb6836440ull,	/* or tmud, rf17, rf17           ; nop */
  0x3c003346bbf80640ull,	/* nop                           ; mov tmuau, rf25 */
  0x3de021983883e601ull,	/* add rf24, rf24, 1             ; nop */
  0x3c0031837883e603ull,	/* min r3, rf24, rf3             ; nop */
  0x0c003006bbcc0240ull,	/* nop                           ; umul24 r0, r3, rf9 */
  0x3c002199388305c0ull,	/* add rf25, r0, rf23            ; nop */
  0x3c00318bb6836440ull,	/* or tmud, rf17, rf17           ; nop */
  0x3c00318bb6836440ull,	/* or tmud, rf17, rf17           ; nop */
  0x3c00318bb6836440ull,	/* or tmud, rf17, rf17           ; nop */
  0x3c00318bb6836440ull,	/* or tmud, rf17, rf17           ; nop */
  0x3c003346bbf80640ull,	/* nop                           ; mov tmuau, rf25 */
  0x3de021983883e601ull,	/* add rf24, rf24, 1             ; nop */
  0x3c0031837883e603ull,	/* min r3, rf24, rf3             ; nop */
  0x0c003006bbcc0240ull,	/* nop                           ; umul24 r0, r3, rf9 */
  0x3c002199388305c0ull,	/* add rf25, r0, rf23            ; nop */
  0x3c00318bb6836440ull,	/* or tmud, rf17, rf17           ; nop */
  0x3c00318bb6836440ull,	/* or tmud, rf17, rf17           ; nop */
  0x3c00318bb6836440ull,	/* or tmud, rf17, rf17           ; nop */
  0x3c00318bb6836440ull,	/* or tmud, rf17, rf17           ; nop */
  0x3c003346bbf80640ull,	/* nop                           ; mov tmuau, rf25 */
  0x3de021983883e601ull,	/* add rf24, rf24, 1             ; nop */
  0x3c0031837883e603ull,	/* min r3, rf24, rf3             ; nop */
  0x0c003006bbcc0240ull,	/* nop                           ; umul24 r0, r3, rf9 */
  0x3c002199388305c0ull,	/* add rf25, r0, rf23            ; nop */
  0x3c00318bb6836440ull,	/* or tmud, rf17, rf17           ; nop */
  0x3c00318bb6836440ull,	/* or tmud, rf17, rf17           ; nop */
  0x3c00318bb6836440ull,	/* or tmud, rf17, rf17           ; nop */
  0x3c00318bb6836440ull,	/* or tmud, rf17, rf17           ; nop */
  0x3c003346bbf80640ull,	/* nop                           ; mov tmuau, rf25 */
  0x3de021983883e601ull,	/* add rf24, rf24, 1             ; nop */
  0x3c0031837883e603ull,	/* min r3, rf24, rf3             ; nop */
  0x0c003006bbcc0240ull,	/* nop                           ; umul24 r0, r3, rf9 */
  0x3c002199388305c0ull,	/* add rf25, r0, rf23            ; nop */
  0x3c00318bb6836440ull,	/* or tmud, rf17, rf17           ; nop */
  0x3c00318bb6836440ull,	/* or tmud, rf17, rf17           ; nop */
  0x3c00318bb6836440ull,	/* or tmud, rf17, rf17           ; nop */
  0x3c00318bb6836440ull,	/* or tmud, rf17, rf17           ; nop */
  0x3c003346bbf80640ull,	/* nop                           ; mov tmuau, rf25 */
  0x3de021983883e601ull,	/* add rf24, rf24, 1             ; nop */
  0x3c0031837883e603ull,	/* min r3, rf24, rf3             ; nop */
  0x0c003006bbcc0240ull,	/* nop                           ; umul24 r0, r3, rf9 */
  0x3c002199388305c0ull,	/* add rf25, r0, rf23            ; nop */
  0x3c00318bb6836440ull,	/* or tmud, rf17, rf17           ; nop */
  0x3c00318bb6836440ull,	/* or tmud, rf17, rf17           ; nop */
  0x3c00318bb6836440ull,	/* or tmud, rf17, rf17           ; nop */
  0x3c00318bb6836440ull,	/* or tmud, rf17, rf17           ; nop */
  0x3c003346bbf80640ull,	/* nop                           ; mov tmuau, rf25 */
  0x3de021983883e601ull,	/* add rf24, rf24, 1             ; nop */
  0x3c0031837883e603ull,	/* min r3, rf24, rf3             ; nop */
  0x0c003006bbcc0240ull,	/* nop                           ; umul24 r0, r3, rf9 */
  0x3c002199388305c0ull,	/* add rf25, r0, rf23            ; nop */
  0x3c00318bb6836440ull,	/* or tmud, rf17, rf17           ; nop */
  0x3c00318bb6836440ull,	/* or tmud, rf17, rf17           ; nop */
  0x3c00318bb6836440ull,	/* or tmud, rf17, rf17           ; nop */
  0x3c00318bb6836440ull,	/* or tmud, rf17, rf17           ; nop */
  0x3c003346bbf80640ull,	/* nop                           ; mov tmuau, rf25 */
  0x3de021983883e601ull,	/* add rf24, rf24, 1             ; nop */
  0x3c0031837883e603ull,	/* min r3, rf24, rf3             ; nop */
  0x0c003006bbcc0240ull,	/* nop                           ; umul24 r0, r3, rf9 */
  0x3c002199388305c0ull,	/* add rf25, r0, rf23            ; nop */
  0x3c00318bb6836440ull,	/* or tmud, rf17, rf17           ; nop */
  0x3c00318bb6836440ull,	/* or tmud, rf17, rf17           ; nop */
  0x3c00318bb6836440ull,	/* or tmud, rf17, rf17           ; nop */
  0x3c00318bb6836440ull,	/* or tmud, rf17, rf17           ; nop */
  0x3c003346bbf80640ull,	/* nop                           ; mov tmuau, rf25 */
  0x3de021983883e601ull,	/* add rf24, rf24, 1             ; nop */
  0x3c0031837883e603ull,	/* min r3, rf24, rf3             ; nop */
  0x0c003006bbcc0240ull,	/* nop                           ; umul24 r0, r3, rf9 */
  0x3c002199388305c0ull,	/* add rf25, r0, rf23            ; nop */
  0x3c00318bb6836440ull,	/* or tmud, rf17, rf17           ; nop */
  0x3c00318bb6836440ull,	/* or tmud, rf17, rf17           ; nop */
  0x3c00318bb6836440ull,	/* or tmud, rf17, rf17           ; nop */
  0x3c00318bb6836440ull,	/* or tmud, rf17, rf17           ; nop */
  0x3c003346bbf80640ull,	/* nop                           ; mov tmuau, rf25 */
  0x3de021983883e601ull,	/* add rf24, rf24, 1             ; nop */
  0x3c0031837883e603ull,	/* min r3, rf24, rf3             ; nop */
  0x0c003006bbcc0240ull,	/* nop                           ; umul24 r0, r3, rf9 */
  0x3c002199388305c0ull,	/* add rf25, r0, rf23            ; nop */
  0x3c00318bb6836440ull,	/* or tmud, rf17, rf17           ; nop */
  0x3c00318bb6836440ull,	/* or tmud, rf17, rf17           ; nop */
  0x3c00318bb6836440ull,	/* or tmud, rf17, rf17           ; nop */
  0x3c00318bb6836440ull,	/* or tmud, rf17, rf17           ; nop */
  0x3c003346bbf80640ull,	/* nop                           ; mov tmuau, rf25 */
  0x3de021983883e601ull,	/* add rf24, rf24, 1             ; nop */
  0x3c0031837883e603ull,	/* min r3, rf24, rf3             ; nop */
  0x0c003006bbcc0240ull,	/* nop                           ; umul24 r0, r3, rf9 */
  0x3c002199388305c0ull,	/* add rf25, r0, rf23            ; nop */
  0x3c00318bb6836440ull,	/* or tmud, rf17, rf17           ; nop */
  0x3c00318bb6836440ull,	/* or tmud, rf17, rf17           ; nop */
  0x3c00318bb6836440ull,	/* or tmud, rf17, rf17           ; nop */
  0x3c00318bb6836440ull,	/* or tmud, rf17, rf17           ; nop */
  0x3c003346bbf80640ull,	/* nop                           ; mov tmuau, rf25 */
  0x3de021983883e601ull,	/* add rf24, rf24, 1             ; nop */
  0x3c0031837883e603ull,	/* min r3, rf24, rf3             ; nop */
  0x0c003006bbcc0240ull,	/* nop                           ; umul24 r0, r3, rf9 */
  0x3c002199388305c0ull,	/* add rf25, r0, rf23            ; nop */
  0x3c00318bb6836440ull,	/* or tmud, rf17, rf17           ; nop */
  0x3c00318bb6836440ull,	/* or tmud, rf17, rf17           ; nop */
  0x3c00318bb6836440ull,	/* or tmud, rf17, rf17           ; nop */
  0x3c00318bb6836440ull,	/* or tmud, rf17, rf17           ; nop */
  0x3c003346bbf80640ull,	/* nop                           ; mov tmuau, rf25 */
  0x3de021983883e601ull,	/* add rf24, rf24, 1             ; nop */
  0x3c0031837883e603ull,	/* min r3, rf24, rf3             ; nop */
  0x0c003006bbcc0240ull,	/* nop                           ; umul24 r0, r3, rf9 */
  0x3c002199388305c0ull,	/* add rf25, r0, rf23            ; nop */
  0x3c00318bb6836440ull,	/* or tmud, rf17, rf17           ; nop */
  0x3c00318bb6836440ull,	/* or tmud, rf17, rf17           ; nop */
  0x3c00318bb6836440ull,	/* or tmud, rf17, rf17           ; nop */
  0x3c00318bb6836440ull,	/* or tmud, rf17, rf17           ; nop */
  0x3c003346bbf80640ull,	/* nop                           ; mov tmuau, rf25 */
  0x3c003186bb815000ull,	/* tmuwt -                       ; nop */
  0x3c203186bb800000ull,	/* nop                           ; nop                         ; thrsw */
  0x3c003186bb800000ull,	/* nop                           ; nop */
  0x3c003186bb800000ull,	/* nop                           ; nop */
};
static const uint64_t scale_v4_full8[] = {
  0x3d807186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf1 */
  0x3d80f186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf3 */
  0x3d813186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf4 */
  0x3d817186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf5 */
  0x3d81b186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf6 */
  0x3d81f186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf7 */
  0x3d823186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf8 */
  0x3d827186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf9 */
  0x3d82b186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf10 */
  0x3d82f186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf11 */
  0x3d833186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf12 */
  0x3d837186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf13 */
  0x3d83b186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf14 */
  0x3d83f186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf15 */
  0x3d843186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf16 */
  0x3d847186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf17 */
  0x3c003186bb800000ull,	/* nop                           ; nop */
  0x3de031807c83e010ull,	/* shl r0, rf0, -16              ; nop */
  0x3de031807d83800aull,	/* shr r0, r0, 10                ; nop */
  0x3c003181bb802000ull,	/* eidx r1                       ; nop */
  0x3de031817c839002ull,	/* shl r1, r1, 2                 ; nop */
  0x3c00318038808000ull,	/* add r0, r0, r1                ; nop */
  0x3de031823c83e043ull,	/* sub r2, rf1, 3                ; nop */
  0x3c00219278810000ull,	/* min rf18, r0, r2              ; nop */
  0x3c0031823883e112ull,	/* add r2, rf4, rf18             ; nop */
  0x3c003182fc802000ull,	/* itof r2, r2                   ; nop */
  0x3de031820583a027ull,	/* fadd r2, r2, 0x3f000000       ; nop */
  0x540014c6bbc80180ull,	/* nop                           ; fmul rf19, r2, rf6 */
  0x3c0031823883e112ull,	/* add r2, rf4, rf18             ; nop */
  0x3de031823883a001ull,	/* add r2, r2, 1                 ; nop */
  0x3c003182fc802000ull,	/* itof r2, r2                   ; nop */
  0x3de031820583a027ull,	/* fadd r2, r2, 0x3f000000       ; nop */
  0x54001506bbc80180ull,	/* nop                           ; fmul rf20, r2, rf6 */
  0x3c0031823883e112ull,	/* add r2, rf4, rf18             ; nop */
  0x3de031823883a002ull,	/* add r2, r2, 2                 ; nop */
  0x3c003182fc802000ull,	/* itof r2, r2                   ; nop */
  0x3de031820583a027ull,	/* fadd r2, r2, 0x3f000000       ; nop */
  0x54001546bbc80180ull,	/* nop                           ; fmul rf21, r2, rf6 */
  0x3c0031823883e112ull,	/* add r2, rf4, rf18             ; nop */
  0x3de031823883a003ull,	/* add r2, r2, 3                 ; nop */
  0x3c003182fc802000ull,	/* itof r2, r2                   ; nop */
  0x3de031820583a027ull,	/* fadd r2, r2, 0x3f000000       ; nop */
  0x54001586bbc80180ull,	/* nop                           ; fmul rf22, r2, rf6 */
  0x3c0031807c83e48aull,	/* shl r0, rf18, rf10            ; nop */
  0x3c00219738830200ull,	/* add rf23, r0, rf8             ; nop */
  0x3de031817d83e010ull,	/* shr r1, rf0, -16              ; nop */
  0x3de021987c839003ull,	/* shl rf24, r1, 3               ; nop */
  0x3c0031837883e603ull,	/* min r3, rf24, rf3             ; nop */
  0x0c003006bbcc0240ull,	/* nop                           ; umul24 r0, r3, rf9 */
  0x3c002199388305c0ull,	/* add rf25, r0, rf23            ; nop */
  0x3c0031823881e140ull,	/* add r2, rf5, r3               ; nop */
  0x3c003182fc802000ull,	/* itof r2, r2                   ; nop */
  0x3de031820583a027ull,	/* fadd r2, r2, 0x3f000000       ; nop */
  0x54001686bbc801c0ull,	/* nop                           ; fmul rf26, r2, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbf80680ull,	/* nop                           ; mov tmut, rf26 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbf80680ull,	/* nop                           ; mov tmut, rf26 */
  0x3c003846bbf80500ull,	/* nop                           ; mov tmus, rf20 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbf80680ull,	/* nop                           ; mov tmut, rf26 */
  0x3c003846bbf80540ull,	/* nop                           ; mov tmus, rf21 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbf80680ull,	/* nop                           ; mov tmut, rf26 */
  0x3c003846bbf80580ull,	/* nop                           ; mov tmus, rf22 */
  0x3c86f186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf27 */
  0x3c873186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf28 */
  0x3c877186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf29 */
  0x3c87b186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf30 */
  0x3c87f186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf31 */
  0x3c883186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf32 */
  0x3c887186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf33 */
  0x3c88b186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf34 */
  0x3c003186bb800000ull,	/* nop                           ; nop */
  0x64003006bbf806cbull,	/* nop                           ; fmul r0, rf27.l, rf11 */
  0x74003040f5f986ccull,	/* ftoin r0, r0                  ; fmul r1, rf27.h, rf12 */
  0x64003081f5f9970dull,	/* ftoin r1, r1                  ; fmul r2, rf28.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c0031817c8313c0ull,	/* shl r1, r1, rf15              ; nop */
  0x3c003180b6808000ull,	/* or r0, r0, r1                 ; nop */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3c00318bb6830440ull,	/* or tmud, r0, rf17             ; nop */
  0x64003006bbf8074bull,	/* nop                           ; fmul r0, rf29.l, rf11 */
  0x74003040f5f9874cull,	/* ftoin r0, r0                  ; fmul r1, rf29.h, rf12 */
  0x64003081f5f9978dull,	/* ftoin r1, r1                  ; fmul r2, rf30.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c0031817c8313c0ull,	/* shl r1, r1, rf15              ; nop */
  0x3c003180b6808000ull,	/* or r0, r0, r1                 ; nop */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3c00318bb6830440ull,	/* or tmud, r0, rf17             ; nop */
  0x64003006bbf807cbull,	/* nop                           ; fmul r0, rf31.l, rf11 */
  0x74003040f5f987ccull,	/* ftoin r0, r0                  ; fmul r1, rf31.h, rf12 */
  0x64003081f5f9980dull,	/* ftoin r1, r1                  ; fmul r2, rf32.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c0031817c8313c0ull,	/* shl r1, r1, rf15              ; nop */
  0x3c003180b6808000ull,	/* or r0, r0, r1                 ; nop */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3c00318bb6830440ull,	/* or tmud, r0, rf17             ; nop */
  0x64003006bbf8084bull,	/* nop                           ; fmul r0, rf33.l, rf11 */
  0x74003040f5f9884cull,	/* ftoin r0, r0                  ; fmul r1, rf33.h, rf12 */
  0x64003081f5f9988dull,	/* ftoin r1, r1                  ; fmul r2, rf34.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c0031817c8313c0ull,	/* shl r1, r1, rf15              ; nop */
  0x3c003180b6808000ull,	/* or r0, r0, r1                 ; nop */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3c00318bb6830440ull,	/* or tmud, r0, rf17             ; nop */
  0x3c003346bbf80640ull,	/* nop                           ; mov tmuau, rf25 */
  0x3de021983883e601ull,	/* add rf24, rf24, 1             ; nop */
  0x3c0031837883e603ull,	/* min r3, rf24, rf3             ; nop */
  0x0c003006bbcc0240ull,	/* nop                           ; umul24 r0, r3, rf9 */
  0x3c002199388305c0ull,	/* add rf25, r0, rf23            ; nop */
  0x3c0031823881e140ull,	/* add r2, rf5, r3               ; nop */
  0x3c003182fc802000ull,	/* itof r2, r2                   ; nop */
  0x3de031820583a027ull,	/* fadd r2, r2, 0x3f000000       ; nop */
  0x54001686bbc801c0ull,	/* nop                           ; fmul rf26, r2, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbf80680ull,	/* nop                           ; mov tmut, rf26 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbf80680ull,	/* nop                           ; mov tmut, rf26 */
  0x3c003846bbf80500ull,	/* nop                           ; mov tmus, rf20 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbf80680ull,	/* nop                           ; mov tmut, rf26 */
  0x3c003846bbf80540ull,	/* nop                           ; mov tmus, rf21 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbf80680ull,	/* nop                           ; mov tmut, rf26 */
  0x3c003846bbf80580ull,	/* nop                           ; mov tmus, rf22 */
  0x3c86f186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf27 */
  0x3c873186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf28 */
  0x3c877186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf29 */
  0x3c87b186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf30 */
  0x3c87f186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf31 */
  0x3c883186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf32 */
  0x3c887186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf33 */
  0x3c88b186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf34 */
  0x3c003186bb800000ull,	/* nop                           ; nop */
  0x64003006bbf806cbull,	/* nop                           ; fmul r0, rf27.l, rf11 */
  0x74003040f5f986ccull,	/* ftoin r0, r0                  ; fmul r1, rf27.h, rf12 */
  0x64003081f5f9970dull,	/* ftoin r1, r1                  ; fmul r2, rf28.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c0031817c8313c0ull,	/* shl r1, r1, rf15              ; nop */
  0x3c003180b6808000ull,	/* or r0, r0, r1                 ; nop */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3c00318bb6830440ull,	/* or tmud, r0, rf17             ; nop */
  0x64003006bbf8074bull,	/* nop                           ; fmul r0, rf29.l, rf11 */
  0x74003040f5f9874cull,	/* ftoin r0, r0                  ; fmul r1, rf29.h, rf12 */
  0x64003081f5f9978dull,	/* ftoin r1, r1                  ; fmul r2, rf30.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c0031817c8313c0ull,	/* shl r1, r1, rf15              ; nop */
  0x3c003180b6808000ull,	/* or r0, r0, r1                 ; nop */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3c00318bb6830440ull,	/* or tmud, r0, rf17             ; nop */
  0x64003006bbf807cbull,	/* nop                           ; fmul r0, rf31.l, rf11 */
  0x74003040f5f987ccull,	/* ftoin r0, r0                  ; fmul r1, rf31.h, rf12 */
  0x64003081f5f9980dull,	/* ftoin r1, r1                  ; fmul r2, rf32.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c0031817c8313c0ull,	/* shl r1, r1, rf15              ; nop */
  0x3c003180b6808000ull,	/* or r0, r0, r1                 ; nop */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3c00318bb6830440ull,	/* or tmud, r0, rf17             ; nop */
  0x64003006bbf8084bull,	/* nop                           ; fmul r0, rf33.l, rf11 */
  0x74003040f5f9884cull,	/* ftoin r0, r0                  ; fmul r1, rf33.h, rf12 */
  0x64003081f5f9988dull,	/* ftoin r1, r1                  ; fmul r2, rf34.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c0031817c8313c0ull,	/* shl r1, r1, rf15              ; nop */
  0x3c003180b6808000ull,	/* or r0, r0, r1                 ; nop */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3c00318bb6830440ull,	/* or tmud, r0, rf17             ; nop */
  0x3c003346bbf80640ull,	/* nop                           ; mov tmuau, rf25 */
  0x3de021983883e601ull,	/* add rf24, rf24, 1             ; nop */
  0x3c0031837883e603ull,	/* min r3, rf24, rf3             ; nop */
  0x0c003006bbcc0240ull,	/* nop                           ; umul24 r0, r3, rf9 */
  0x3c002199388305c0ull,	/* add rf25, r0, rf23            ; nop */
  0x3c0031823881e140ull,	/* add r2, rf5, r3               ; nop */
  0x3c003182fc802000ull,	/* itof r2, r2                   ; nop */
  0x3de031820583a027ull,	/* fadd r2, r2, 0x3f000000       ; nop */
  0x54001686bbc801c0ull,	/* nop                           ; fmul rf26, r2, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbf80680ull,	/* nop                           ; mov tmut, rf26 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbf80680ull,	/* nop                           ; mov tmut, rf26 */
  0x3c003846bbf80500ull,	/* nop                           ; mov tmus, rf20 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbf80680ull,	/* nop                           ; mov tmut, rf26 */
  0x3c003846bbf80540ull,	/* nop                           ; mov tmus, rf21 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbf80680ull,	/* nop                           ; mov tmut, rf26 */
  0x3c003846bbf80580ull,	/* nop                           ; mov tmus, rf22 */
  0x3c86f186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf27 */
  0x3c873186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf28 */
  0x3c877186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf29 */
  0x3c87b186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf30 */
  0x3c87f186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf31 */
  0x3c883186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf32 */
  0x3c887186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf33 */
  0x3c88b186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf34 */
  0x3c003186bb800000ull,	/* nop                           ; nop */
  0x64003006bbf806cbull,	/* nop                           ; fmul r0, rf27.l, rf11 */
  0x74003040f5f986ccull,	/* ftoin r0, r0                  ; fmul r1, rf27.h, rf12 */
  0x64003081f5f9970dull,	/* ftoin r1, r1                  ; fmul r2, rf28.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c0031817c8313c0ull,	/* shl r1, r1, rf15              ; nop */
  0x3c003180b6808000ull,	/* or r0, r0, r1                 ; nop */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3c00318bb6830440ull,	/* or tmud, r0, rf17             ; nop */
  0x64003006bbf8074bull,	/* nop                           ; fmul r0, rf29.l, rf11 */
  0x74003040f5f9874cull,	/* ftoin r0, r0                  ; fmul r1, rf29.h, rf12 */
  0x64003081f5f9978dull,	/* ftoin r1, r1                  ; fmul r2, rf30.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c0031817c8313c0ull,	/* shl r1, r1, rf15              ; nop */
  0x3c003180b6808000ull,	/* or r0, r0, r1                 ; nop */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3c00318bb6830440ull,	/* or tmud, r0, rf17             ; nop */
  0x64003006bbf807cbull,	/* nop                           ; fmul r0, rf31.l, rf11 */
  0x74003040f5f987ccull,	/* ftoin r0, r0                  ; fmul r1, rf31.h, rf12 */
  0x64003081f5f9980dull,	/* ftoin r1, r1                  ; fmul r2, rf32.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c0031817c8313c0ull,	/* shl r1, r1, rf15              ; nop */
  0x3c003180b6808000ull,	/* or r0, r0, r1                 ; nop */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3c00318bb6830440ull,	/* or tmud, r0, rf17             ; nop */
  0x64003006bbf8084bull,	/* nop                           ; fmul r0, rf33.l, rf11 */
  0x74003040f5f9884cull,	/* ftoin r0, r0                  ; fmul r1, rf33.h, rf12 */
  0x64003081f5f9988dull,	/* ftoin r1, r1                  ; fmul r2, rf34.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c0031817c8313c0ull,	/* shl r1, r1, rf15              ; nop */
  0x3c003180b6808000ull,	/* or r0, r0, r1                 ; nop */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3c00318bb6830440ull,	/* or tmud, r0, rf17             ; nop */
  0x3c003346bbf80640ull,	/* nop                           ; mov tmuau, rf25 */
  0x3de021983883e601ull,	/* add rf24, rf24, 1             ; nop */
  0x3c0031837883e603ull,	/* min r3, rf24, rf3             ; nop */
  0x0c003006bbcc0240ull,	/* nop                           ; umul24 r0, r3, rf9 */
  0x3c002199388305c0ull,	/* add rf25, r0, rf23            ; nop */
  0x3c0031823881e140ull,	/* add r2, rf5, r3               ; nop */
  0x3c003182fc802000ull,	/* itof r2, r2                   ; nop */
  0x3de031820583a027ull,	/* fadd r2, r2, 0x3f000000       ; nop */
  0x54001686bbc801c0ull,	/* nop                           ; fmul rf26, r2, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbf80680ull,	/* nop                           ; mov tmut, rf26 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbf80680ull,	/* nop                           ; mov tmut, rf26 */
  0x3c003846bbf80500ull,	/* nop                           ; mov tmus, rf20 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbf80680ull,	/* nop                           ; mov tmut, rf26 */
  0x3c003846bbf80540ull,	/* nop                           ; mov tmus, rf21 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbf80680ull,	/* nop                           ; mov tmut, rf26 */
  0x3c003846bbf80580ull,	/* nop                           ; mov tmus, rf22 */
  0x3c86f186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf27 */
  0x3c873186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf28 */
  0x3c877186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf29 */
  0x3c87b186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf30 */
  0x3c87f186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf31 */
  0x3c883186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf32 */
  0x3c887186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf33 */
  0x3c88b186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf34 */
  0x3c003186bb800000ull,	/* nop                           ; nop */
  0x64003006bbf806cbull,	/* nop                           ; fmul r0, rf27.l, rf11 */
  0x74003040f5f986ccull,	/* ftoin r0, r0                  ; fmul r1, rf27.h, rf12 */
  0x64003081f5f9970dull,	/* ftoin r1, r1                  ; fmul r2, rf28.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c0031817c8313c0ull,	/* shl r1, r1, rf15              ; nop */
  0x3c003180b6808000ull,	/* or r0, r0, r1                 ; nop */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3c00318bb6830440ull,	/* or tmud, r0, rf17             ; nop */
  0x64003006bbf8074bull,	/* nop                           ; fmul r0, rf29.l, rf11 */
  0x74003040f5f9874cull,	/* ftoin r0, r0                  ; fmul r1, rf29.h, rf12 */
  0x64003081f5f9978dull,	/* ftoin r1, r1                  ; fmul r2, rf30.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c0031817c8313c0ull,	/* shl r1, r1, rf15              ; nop */
  0x3c003180b6808000ull,	/* or r0, r0, r1                 ; nop */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3c00318bb6830440ull,	/* or tmud, r0, rf17             ; nop */
  0x64003006bbf807cbull,	/* nop                           ; fmul r0, rf31.l, rf11 */
  0x74003040f5f987ccull,	/* ftoin r0, r0                  ; fmul r1, rf31.h, rf12 */
  0x64003081f5f9980dull,	/* ftoin r1, r1                  ; fmul r2, rf32.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c0031817c8313c0ull,	/* shl r1, r1, rf15              ; nop */
  0x3c003180b6808000ull,	/* or r0, r0, r1                 ; nop */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3c00318bb6830440ull,	/* or tmud, r0, rf17             ; nop */
  0x64003006bbf8084bull,	/* nop                           ; fmul r0, rf33.l, rf11 */
  0x74003040f5f9884cull,	/* ftoin r0, r0                  ; fmul r1, rf33.h, rf12 */
  0x64003081f5f9988dull,	/* ftoin r1, r1                  ; fmul r2, rf34.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c0031817c8313c0ull,	/* shl r1, r1, rf15              ; nop */
  0x3c003180b6808000ull,	/* or r0, r0, r1                 ; nop */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3c00318bb6830440ull,	/* or tmud, r0, rf17             ; nop */
  0x3c003346bbf80640ull,	/* nop                           ; mov tmuau, rf25 */
  0x3de021983883e601ull,	/* add rf24, rf24, 1             ; nop */
  0x3c0031837883e603ull,	/* min r3, rf24, rf3             ; nop */
  0x0c003006bbcc0240ull,	/* nop                           ; umul24 r0, r3, rf9 */
  0x3c002199388305c0ull,	/* add rf25, r0, rf23            ; nop */
  0x3c0031823881e140ull,	/* add r2, rf5, r3               ; nop */
  0x3c003182fc802000ull,	/* itof r2, r2                   ; nop */
  0x3de031820583a027ull,	/* fadd r2, r2, 0x3f000000       ; nop */
  0x54001686bbc801c0ull,	/* nop                           ; fmul rf26, r2, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbf80680ull,	/* nop                           ; mov tmut, rf26 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbf80680ull,	/* nop                           ; mov tmut, rf26 */
  0x3c003846bbf80500ull,	/* nop                           ; mov tmus, rf20 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbf80680ull,	/* nop                           ; mov tmut, rf26 */
  0x3c003846bbf80540ull,	/* nop                           ; mov tmus, rf21 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbf80680ull,	/* nop                           ; mov tmut, rf26 */
  0x3c003846bbf80580ull,	/* nop                           ; mov tmus, rf22 */
  0x3c86f186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf27 */
  0x3c873186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf28 */
  0x3c877186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf29 */
  0x3c87b186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf30 */
  0x3c87f186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf31 */
  0x3c883186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf32 */
  0x3c887186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf33 */
  0x3c88b186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf34 */
  0x3c003186bb800000ull,	/* nop                           ; nop */
  0x64003006bbf806cbull,	/* nop                           ; fmul r0, rf27.l, rf11 */
  0x74003040f5f986ccull,	/* ftoin r0, r0                  ; fmul r1, rf27.h, rf12 */
  0x64003081f5f9970dull,	/* ftoin r1, r1                  ; fmul r2, rf28.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c0031817c8313c0ull,	/* shl r1, r1, rf15              ; nop */
  0x3c003180b6808000ull,	/* or r0, r0, r1                 ; nop */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3c00318bb6830440ull,	/* or tmud, r0, rf17             ; nop */
  0x64003006bbf8074bull,	/* nop                           ; fmul r0, rf29.l, rf11 */
  0x74003040f5f9874cull,	/* ftoin r0, r0                  ; fmul r1, rf29.h, rf12 */
  0x64003081f5f9978dull,	/* ftoin r1, r1                  ; fmul r2, rf30.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c0031817c8313c0ull,	/* shl r1, r1, rf15              ; nop */
  0x3c003180b6808000ull,	/* or r0, r0, r1                 ; nop */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3c00318bb6830440ull,	/* or tmud, r0, rf17             ; nop */
  0x64003006bbf807cbull,	/* nop                           ; fmul r0, rf31.l, rf11 */
  0x74003040f5f987ccull,	/* ftoin r0, r0                  ; fmul r1, rf31.h, rf12 */
  0x64003081f5f9980dull,	/* ftoin r1, r1                  ; fmul r2, rf32.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c0031817c8313c0ull,	/* shl r1, r1, rf15              ; nop */
  0x3c003180b6808000ull,	/* or r0, r0, r1                 ; nop */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3c00318bb6830440ull,	/* or tmud, r0, rf17             ; nop */
  0x64003006bbf8084bull,	/* nop                           ; fmul r0, rf33.l, rf11 */
  0x74003040f5f9884cull,	/* ftoin r0, r0                  ; fmul r1, rf33.h, rf12 */
  0x64003081f5f9988dull,	/* ftoin r1, r1                  ; fmul r2, rf34.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c0031817c8313c0ull,	/* shl r1, r1, rf15              ; nop */
  0x3c003180b6808000ull,	/* or r0, r0, r1                 ; nop */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3c00318bb6830440ull,	/* or tmud, r0, rf17             ; nop */
  0x3c003346bbf80640ull,	/* nop                           ; mov tmuau, rf25 */
  0x3de021983883e601ull,	/* add rf24, rf24, 1             ; nop */
  0x3c0031837883e603ull,	/* min r3, rf24, rf3             ; nop */
  0x0c003006bbcc0240ull,	/* nop                           ; umul24 r0, r3, rf9 */
  0x3c002199388305c0ull,	/* add rf25, r0, rf23            ; nop */
  0x3c0031823881e140ull,	/* add r2, rf5, r3               ; nop */
  0x3c003182fc802000ull,	/* itof r2, r2                   ; nop */
  0x3de031820583a027ull,	/* fadd r2, r2, 0x3f000000       ; nop */
  0x54001686bbc801c0ull,	/* nop                           ; fmul rf26, r2, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbf80680ull,	/* nop                           ; mov tmut, rf26 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbf80680ull,	/* nop                           ; mov tmut, rf26 */
  0x3c003846bbf80500ull,	/* nop                           ; mov tmus, rf20 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbf80680ull,	/* nop                           ; mov tmut, rf26 */
  0x3c003846bbf80540ull,	/* nop                           ; mov tmus, rf21 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbf80680ull,	/* nop                           ; mov tmut, rf26 */
  0x3c003846bbf80580ull,	/* nop                           ; mov tmus, rf22 */
  0x3c86f186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf27 */
  0x3c873186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf28 */
  0x3c877186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf29 */
  0x3c87b186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf30 */
  0x3c87f186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf31 */
  0x3c883186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf32 */
  0x3c887186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf33 */
  0x3c88b186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf34 */
  0x3c003186bb800000ull,	/* nop                           ; nop */
  0x64003006bbf806cbull,	/* nop                           ; fmul r0, rf27.l, rf11 */
  0x74003040f5f986ccull,	/* ftoin r0, r0                  ; fmul r1, rf27.h, rf12 */
  0x64003081f5f9970dull,	/* ftoin r1, r1                  ; fmul r2, rf28.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c0031817c8313c0ull,	/* shl r1, r1, rf15              ; nop */
  0x3c003180b6808000ull,	/* or r0, r0, r1                 ; nop */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3c00318bb6830440ull,	/* or tmud, r0, rf17             ; nop */
  0x64003006bbf8074bull,	/* nop                           ; fmul r0, rf29.l, rf11 */
  0x74003040f5f9874cull,	/* ftoin r0, r0                  ; fmul r1, rf29.h, rf12 */
  0x64003081f5f9978dull,	/* ftoin r1, r1                  ; fmul r2, rf30.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c0031817c8313c0ull,	/* shl r1, r1, rf15              ; nop */
  0x3c003180b6808000ull,	/* or r0, r0, r1                 ; nop */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3c00318bb6830440ull,	/* or tmud, r0, rf17             ; nop */
  0x64003006bbf807cbull,	/* nop                           ; fmul r0, rf31.l, rf11 */
  0x74003040f5f987ccull,	/* ftoin r0, r0                  ; fmul r1, rf31.h, rf12 */
  0x64003081f5f9980dull,	/* ftoin r1, r1                  ; fmul r2, rf32.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c0031817c8313c0ull,	/* shl r1, r1, rf15              ; nop */
  0x3c003180b6808000ull,	/* or r0, r0, r1                 ; nop */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3c00318bb6830440ull,	/* or tmud, r0, rf17             ; nop */
  0x64003006bbf8084bull,	/* nop                           ; fmul r0, rf33.l, rf11 */
  0x74003040f5f9884cull,	/* ftoin r0, r0                  ; fmul r1, rf33.h, rf12 */
  0x64003081f5f9988dull,	/* ftoin r1, r1                  ; fmul r2, rf34.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c0031817c8313c0ull,	/* shl r1, r1, rf15              ; nop */
  0x3c003180b6808000ull,	/* or r0, r0, r1                 ; nop */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3c00318bb6830440ull,	/* or tmud, r0, rf17             ; nop */
  0x3c003346bbf80640ull,	/* nop                           ; mov tmuau, rf25 */
  0x3de021983883e601ull,	/* add rf24, rf24, 1             ; nop */
  0x3c0031837883e603ull,	/* min r3, rf24, rf3             ; nop */
  0x0c003006bbcc0240ull,	/* nop                           ; umul24 r0, r3, rf9 */
  0x3c002199388305c0ull,	/* add rf25, r0, rf23            ; nop */
  0x3c0031823881e140ull,	/* add r2, rf5, r3               ; nop */
  0x3c003182fc802000ull,	/* itof r2, r2                   ; nop */
  0x3de031820583a027ull,	/* fadd r2, r2, 0x3f000000       ; nop */
  0x54001686bbc801c0ull,	/* nop                           ; fmul rf26, r2, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbf80680ull,	/* nop                           ; mov tmut, rf26 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbf80680ull,	/* nop                           ; mov tmut, rf26 */
  0x3c003846bbf80500ull,	/* nop                           ; mov tmus, rf20 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbf80680ull,	/* nop                           ; mov tmut, rf26 */
  0x3c003846bbf80540ull,	/* nop                           ; mov tmus, rf21 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbf80680ull,	/* nop                           ; mov tmut, rf26 */
  0x3c003846bbf80580ull,	/* nop                           ; mov tmus, rf22 */
  0x3c86f186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf27 */
  0x3c873186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf28 */
  0x3c877186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf29 */
  0x3c87b186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf30 */
  0x3c87f186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf31 */
  0x3c883186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf32 */
  0x3c887186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf33 */
  0x3c88b186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf34 */
  0x3c003186bb800000ull,	/* nop                           ; nop */
  0x64003006bbf806cbull,	/* nop                           ; fmul r0, rf27.l, rf11 */
  0x74003040f5f986ccull,	/* ftoin r0, r0                  ; fmul r1, rf27.h, rf12 */
  0x64003081f5f9970dull,	/* ftoin r1, r1                  ; fmul r2, rf28.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c0031817c8313c0ull,	/* shl r1, r1, rf15              ; nop */
  0x3c003180b6808000ull,	/* or r0, r0, r1                 ; nop */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3c00318bb6830440ull,	/* or tmud, r0, rf17             ; nop */
  0x64003006bbf8074bull,	/* nop                           ; fmul r0, rf29.l, rf11 */
  0x74003040f5f9874cull,	/* ftoin r0, r0                  ; fmul r1, rf29.h, rf12 */
  0x64003081f5f9978dull,	/* ftoin r1, r1                  ; fmul r2, rf30.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c0031817c8313c0ull,	/* shl r1, r1, rf15              ; nop */
  0x3c003180b6808000ull,	/* or r0, r0, r1                 ; nop */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3c00318bb6830440ull,	/* or tmud, r0, rf17             ; nop */
  0x64003006bbf807cbull,	/* nop                           ; fmul r0, rf31.l, rf11 */
  0x74003040f5f987ccull,	/* ftoin r0, r0                  ; fmul r1, rf31.h, rf12 */
  0x64003081f5f9980dull,	/* ftoin r1, r1                  ; fmul r2, rf32.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c0031817c8313c0ull,	/* shl r1, r1, rf15              ; nop */
  0x3c003180b6808000ull,	/* or r0, r0, r1                 ; nop */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3c00318bb6830440ull,	/* or tmud, r0, rf17             ; nop */
  0x64003006bbf8084bull,	/* nop                           ; fmul r0, rf33.l, rf11 */
  0x74003040f5f9884cull,	/* ftoin r0, r0                  ; fmul r1, rf33.h, rf12 */
  0x64003081f5f9988dull,	/* ftoin r1, r1                  ; fmul r2, rf34.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c0031817c8313c0ull,	/* shl r1, r1, rf15              ; nop */
  0x3c003180b6808000ull,	/* or r0, r0, r1                 ; nop */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3c00318bb6830440ull,	/* or tmud, r0, rf17             ; nop */
  0x3c003346bbf80640ull,	/* nop                           ; mov tmuau, rf25 */
  0x3de021983883e601ull,	/* add rf24, rf24, 1             ; nop */
  0x3c0031837883e603ull,	/* min r3, rf24, rf3             ; nop */
  0x0c003006bbcc0240ull,	/* nop                           ; umul24 r0, r3, rf9 */
  0x3c002199388305c0ull,	/* add rf25, r0, rf23            ; nop */
  0x3c0031823881e140ull,	/* add r2, rf5, r3               ; nop */
  0x3c003182fc802000ull,	/* itof r2, r2                   ; nop */
  0x3de031820583a027ull,	/* fadd r2, r2, 0x3f000000       ; nop */
  0x54001686bbc801c0ull,	/* nop                           ; fmul rf26, r2, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbf80680ull,	/* nop                           ; mov tmut, rf26 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbf80680ull,	/* nop                           ; mov tmut, rf26 */
  0x3c003846bbf80500ull,	/* nop                           ; mov tmus, rf20 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbf80680ull,	/* nop                           ; mov tmut, rf26 */
  0x3c003846bbf80540ull,	/* nop                           ; mov tmus, rf21 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbf80680ull,	/* nop                           ; mov tmut, rf26 */
  0x3c003846bbf80580ull,	/* nop                           ; mov tmus, rf22 */
  0x3c86f186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf27 */
  0x3c873186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf28 */
  0x3c877186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf29 */
  0x3c87b186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf30 */
  0x3c87f186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf31 */
  0x3c883186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf32 */
  0x3c887186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf33 */
  0x3c88b186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf34 */
  0x3c003186bb800000ull,	/* nop                           ; nop */
  0x64003006bbf806cbull,	/* nop                           ; fmul r0, rf27.l, rf11 */
  0x74003040f5f986ccull,	/* ftoin r0, r0                  ; fmul r1, rf27.h, rf12 */
  0x64003081f5f9970dull,	/* ftoin r1, r1                  ; fmul r2, rf28.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c0031817c8313c0ull,	/* shl r1, r1, rf15              ; nop */
  0x3c003180b6808000ull,	/* or r0, r0, r1                 ; nop */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3c00318bb6830440ull,	/* or tmud, r0, rf17             ; nop */
  0x64003006bbf8074bull,	/* nop                           ; fmul r0, rf29.l, rf11 */
  0x74003040f5f9874cull,	/* ftoin r0, r0                  ; fmul r1, rf29.h, rf12 */
  0x64003081f5f9978dull,	/* ftoin r1, r1                  ; fmul r2, rf30.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c0031817c8313c0ull,	/* shl r1, r1, rf15              ; nop */
  0x3c003180b6808000ull,	/* or r0, r0, r1                 ; nop */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3c00318bb6830440ull,	/* or tmud, r0, rf17             ; nop */
  0x64003006bbf807cbull,	/* nop                           ; fmul r0, rf31.l, rf11 */
  0x74003040f5f987ccull,	/* ftoin r0, r0                  ; fmul r1, rf31.h, rf12 */
  0x64003081f5f9980dull,	/* ftoin r1, r1                  ; fmul r2, rf32.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c0031817c8313c0ull,	/* shl r1, r1, rf15              ; nop */
  0x3c003180b6808000ull,	/* or r0, r0, r1                 ; nop */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3c00318bb6830440ull,	/* or tmud, r0, rf17             ; nop */
  0x64003006bbf8084bull,	/* nop                           ; fmul r0, rf33.l, rf11 */
  0x74003040f5f9884cull,	/* ftoin r0, r0                  ; fmul r1, rf33.h, rf12 */
  0x64003081f5f9988dull,	/* ftoin r1, r1                  ; fmul r2, rf34.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c0031817c8313c0ull,	/* shl r1, r1, rf15              ; nop */
  0x3c003180b6808000ull,	/* or r0, r0, r1                 ; nop */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3c00318bb6830440ull,	/* or tmud, r0, rf17             ; nop */
  0x3c003346bbf80640ull,	/* nop                           ; mov tmuau, rf25 */
  0x3c003186bb815000ull,	/* tmuwt -                       ; nop */
  0x3c203186bb800000ull,	/* nop                           ; nop                         ; thrsw */
  0x3c003186bb800000ull,	/* nop                           ; nop */
  0x3c003186bb800000ull,	/* nop                           ; nop */
};
static const uint64_t scale4t_8[] = {
  0x3d807186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf1 */
  0x3d80f186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf3 */
  0x3d813186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf4 */
  0x3d817186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf5 */
  0x3d81b186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf6 */
  0x3d81f186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf7 */
  0x3d823186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf8 */
  0x3d827186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf9 */
  0x3d82b186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf10 */
  0x3d82f186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf11 */
  0x3d833186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf12 */
  0x3d837186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf13 */
  0x3d83b186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf14 */
  0x3d83f186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf15 */
  0x3d843186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf16 */
  0x3d847186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf17 */
  0x3c003186bb800000ull,	/* nop                           ; nop */
  0x3de031807c83e010ull,	/* shl r0, rf0, -16              ; nop */
  0x3de031807d83800cull,	/* shr r0, r0, 12                ; nop */
  0x3c003181bb802000ull,	/* eidx r1                       ; nop */
  0x3c00318038808000ull,	/* add r0, r0, r1                ; nop */
  0x3c00318078830040ull,	/* min r0, r0, rf1               ; nop */
  0x3de031817d83e010ull,	/* shr r1, rf0, -16              ; nop */
  0x3c00148238e06100ull,	/* add r2, rf4, r0               ; mov rf18, r0 */
  0x3c003182fc802000ull,	/* itof r2, r2                   ; nop */
  0x3de031820583a027ull,	/* fadd r2, r2, 0x3f000000       ; nop */
  0x540014c6bbc80180ull,	/* nop                           ; fmul rf19, r2, rf6 */
  0x3c0031807c83e48aull,	/* shl r0, rf18, rf10            ; nop */
  0x3c00219438830200ull,	/* add rf20, r0, rf8             ; nop */
  0x3de021957c839003ull,	/* shl rf21, r1, 3               ; nop */
  0x3de031833883e540ull,	/* add r3, rf21, 0               ; nop */
  0x3c003183788330c0ull,	/* min r3, r3, rf3               ; nop */
  0x0c00300238ede149ull,	/* add r2, rf5, r3               ; umul24 r0, r3, rf9 */
  0x3c003182fc802000ull,	/* itof r2, r2                   ; nop */
  0x3c00219638830500ull,	/* add rf22, r0, rf20            ; nop */
  0x3de031820583a027ull,	/* fadd r2, r2, 0x3f000000       ; nop */
  0x54003086bbc801c0ull,	/* nop                           ; fmul r2, r2, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbe80000ull,	/* nop                           ; mov tmut, r2 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3de031833883e541ull,	/* add r3, rf21, 1               ; nop */
  0x3c003183788330c0ull,	/* min r3, r3, rf3               ; nop */
  0x0c00300238ede149ull,	/* add r2, rf5, r3               ; umul24 r0, r3, rf9 */
  0x3c003182fc802000ull,	/* itof r2, r2                   ; nop */
  0x3c00219738830500ull,	/* add rf23, r0, rf20            ; nop */
  0x3de031820583a027ull,	/* fadd r2, r2, 0x3f000000       ; nop */
  0x54003086bbc801c0ull,	/* nop                           ; fmul r2, r2, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbe80000ull,	/* nop                           ; mov tmut, r2 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3c203186bb800000ull,	/* nop                           ; nop                         ; thrsw */
  0x3de021953883e542ull,	/* add rf21, rf21, 2             ; nop */
  0x3c003186bb800000ull,	/* nop                           ; nop */
  0x3c863186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf24 */
  0x3c867186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf25 */
  0x3c86b186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf26 */
  0x3c86f186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf27 */
  0x64003006bbf8060bull,	/* nop                           ; fmul r0, rf24.l, rf11 */
  0x74003040f5f9860cull,	/* ftoin r0, r0                  ; fmul r1, rf24.h, rf12 */
  0x64003081f5f9964dull,	/* ftoin r1, r1                  ; fmul r2, rf25.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c0031817c8313c0ull,	/* shl r1, r1, rf15              ; nop */
  0x3c003180b6808000ull,	/* or r0, r0, r1                 ; nop */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3c00318bb6830440ull,	/* or tmud, r0, rf17             ; nop */
  0x3c003346bbf80580ull,	/* nop                           ; mov tmuau, rf22 */
  0x64003006bbf8068bull,	/* nop                           ; fmul r0, rf26.l, rf11 */
  0x74003040f5f9868cull,	/* ftoin r0, r0                  ; fmul r1, rf26.h, rf12 */
  0x64003081f5f996cdull,	/* ftoin r1, r1                  ; fmul r2, rf27.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c0031817c8313c0ull,	/* shl r1, r1, rf15              ; nop */
  0x3c003180b6808000ull,	/* or r0, r0, r1                 ; nop */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3c00318bb6830440ull,	/* or tmud, r0, rf17             ; nop */
  0x3c003346bbf805c0ull,	/* nop                           ; mov tmuau, rf23 */
  0x3de031833883e540ull,	/* add r3, rf21, 0               ; nop */
  0x3c003183788330c0ull,	/* min r3, r3, rf3               ; nop */
  0x0c00300238ede149ull,	/* add r2, rf5, r3               ; umul24 r0, r3, rf9 */
  0x3c003182fc802000ull,	/* itof r2, r2                   ; nop */
  0x3c00219638830500ull,	/* add rf22, r0, rf20            ; nop */
  0x3de031820583a027ull,	/* fadd r2, r2, 0x3f000000       ; nop */
  0x54003086bbc801c0ull,	/* nop                           ; fmul r2, r2, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbe80000ull,	/* nop                           ; mov tmut, r2 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3de031833883e541ull,	/* add r3, rf21, 1               ; nop */
  0x3c003183788330c0ull,	/* min r3, r3, rf3               ; nop */
  0x0c00300238ede149ull,	/* add r2, rf5, r3               ; umul24 r0, r3, rf9 */
  0x3c003182fc802000ull,	/* itof r2, r2                   ; nop */
  0x3c00219738830500ull,	/* add rf23, r0, rf20            ; nop */
  0x3de031820583a027ull,	/* fadd r2, r2, 0x3f000000       ; nop */
  0x54003086bbc801c0ull,	/* nop                           ; fmul r2, r2, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbe80000ull,	/* nop                           ; mov tmut, r2 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3c203186bb800000ull,	/* nop                           ; nop                         ; thrsw */
  0x3de021953883e542ull,	/* add rf21, rf21, 2             ; nop */
  0x3c003186bb800000ull,	/* nop                           ; nop */
  0x3c863186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf24 */
  0x3c867186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf25 */
  0x3c86b186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf26 */
  0x3c86f186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf27 */
  0x64003006bbf8060bull,	/* nop                           ; fmul r0, rf24.l, rf11 */
  0x74003040f5f9860cull,	/* ftoin r0, r0                  ; fmul r1, rf24.h, rf12 */
  0x64003081f5f9964dull,	/* ftoin r1, r1                  ; fmul r2, rf25.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c0031817c8313c0ull,	/* shl r1, r1, rf15              ; nop */
  0x3c003180b6808000ull,	/* or r0, r0, r1                 ; nop */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3c00318bb6830440ull,	/* or tmud, r0, rf17             ; nop */
  0x3c003346bbf80580ull,	/* nop                           ; mov tmuau, rf22 */
  0x64003006bbf8068bull,	/* nop                           ; fmul r0, rf26.l, rf11 */
  0x74003040f5f9868cull,	/* ftoin r0, r0                  ; fmul r1, rf26.h, rf12 */
  0x64003081f5f996cdull,	/* ftoin r1, r1                  ; fmul r2, rf27.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c0031817c8313c0ull,	/* shl r1, r1, rf15              ; nop */
  0x3c003180b6808000ull,	/* or r0, r0, r1                 ; nop */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3c00318bb6830440ull,	/* or tmud, r0, rf17             ; nop */
  0x3c003346bbf805c0ull,	/* nop                           ; mov tmuau, rf23 */
  0x3de031833883e540ull,	/* add r3, rf21, 0               ; nop */
  0x3c003183788330c0ull,	/* min r3, r3, rf3               ; nop */
  0x0c00300238ede149ull,	/* add r2, rf5, r3               ; umul24 r0, r3, rf9 */
  0x3c003182fc802000ull,	/* itof r2, r2                   ; nop */
  0x3c00219638830500ull,	/* add rf22, r0, rf20            ; nop */
  0x3de031820583a027ull,	/* fadd r2, r2, 0x3f000000       ; nop */
  0x54003086bbc801c0ull,	/* nop                           ; fmul r2, r2, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbe80000ull,	/* nop                           ; mov tmut, r2 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3de031833883e541ull,	/* add r3, rf21, 1               ; nop */
  0x3c003183788330c0ull,	/* min r3, r3, rf3               ; nop */
  0x0c00300238ede149ull,	/* add r2, rf5, r3               ; umul24 r0, r3, rf9 */
  0x3c003182fc802000ull,	/* itof r2, r2                   ; nop */
  0x3c00219738830500ull,	/* add rf23, r0, rf20            ; nop */
  0x3de031820583a027ull,	/* fadd r2, r2, 0x3f000000       ; nop */
  0x54003086bbc801c0ull,	/* nop                           ; fmul r2, r2, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbe80000ull,	/* nop                           ; mov tmut, r2 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3c203186bb800000ull,	/* nop                           ; nop                         ; thrsw */
  0x3de021953883e542ull,	/* add rf21, rf21, 2             ; nop */
  0x3c003186bb800000ull,	/* nop                           ; nop */
  0x3c863186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf24 */
  0x3c867186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf25 */
  0x3c86b186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf26 */
  0x3c86f186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf27 */
  0x64003006bbf8060bull,	/* nop                           ; fmul r0, rf24.l, rf11 */
  0x74003040f5f9860cull,	/* ftoin r0, r0                  ; fmul r1, rf24.h, rf12 */
  0x64003081f5f9964dull,	/* ftoin r1, r1                  ; fmul r2, rf25.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c0031817c8313c0ull,	/* shl r1, r1, rf15              ; nop */
  0x3c003180b6808000ull,	/* or r0, r0, r1                 ; nop */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3c00318bb6830440ull,	/* or tmud, r0, rf17             ; nop */
  0x3c003346bbf80580ull,	/* nop                           ; mov tmuau, rf22 */
  0x64003006bbf8068bull,	/* nop                           ; fmul r0, rf26.l, rf11 */
  0x74003040f5f9868cull,	/* ftoin r0, r0                  ; fmul r1, rf26.h, rf12 */
  0x64003081f5f996cdull,	/* ftoin r1, r1                  ; fmul r2, rf27.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c0031817c8313c0ull,	/* shl r1, r1, rf15              ; nop */
  0x3c003180b6808000ull,	/* or r0, r0, r1                 ; nop */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3c00318bb6830440ull,	/* or tmud, r0, rf17             ; nop */
  0x3c003346bbf805c0ull,	/* nop                           ; mov tmuau, rf23 */
  0x3de031833883e540ull,	/* add r3, rf21, 0               ; nop */
  0x3c003183788330c0ull,	/* min r3, r3, rf3               ; nop */
  0x0c00300238ede149ull,	/* add r2, rf5, r3               ; umul24 r0, r3, rf9 */
  0x3c003182fc802000ull,	/* itof r2, r2                   ; nop */
  0x3c00219638830500ull,	/* add rf22, r0, rf20            ; nop */
  0x3de031820583a027ull,	/* fadd r2, r2, 0x3f000000       ; nop */
  0x54003086bbc801c0ull,	/* nop                           ; fmul r2, r2, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbe80000ull,	/* nop                           ; mov tmut, r2 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3de031833883e541ull,	/* add r3, rf21, 1               ; nop */
  0x3c003183788330c0ull,	/* min r3, r3, rf3               ; nop */
  0x0c00300238ede149ull,	/* add r2, rf5, r3               ; umul24 r0, r3, rf9 */
  0x3c003182fc802000ull,	/* itof r2, r2                   ; nop */
  0x3c00219738830500ull,	/* add rf23, r0, rf20            ; nop */
  0x3de031820583a027ull,	/* fadd r2, r2, 0x3f000000       ; nop */
  0x54003086bbc801c0ull,	/* nop                           ; fmul r2, r2, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbe80000ull,	/* nop                           ; mov tmut, r2 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3c203186bb800000ull,	/* nop                           ; nop                         ; thrsw */
  0x3c203186bb800000ull,	/* nop                           ; nop                         ; thrsw */
  0x3de021953883e542ull,	/* add rf21, rf21, 2             ; nop */
  0x3c863186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf24 */
  0x3c867186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf25 */
  0x3c86b186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf26 */
  0x3c86f186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf27 */
  0x64003006bbf8060bull,	/* nop                           ; fmul r0, rf24.l, rf11 */
  0x74003040f5f9860cull,	/* ftoin r0, r0                  ; fmul r1, rf24.h, rf12 */
  0x64003081f5f9964dull,	/* ftoin r1, r1                  ; fmul r2, rf25.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c0031817c8313c0ull,	/* shl r1, r1, rf15              ; nop */
  0x3c003180b6808000ull,	/* or r0, r0, r1                 ; nop */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3c00318bb6830440ull,	/* or tmud, r0, rf17             ; nop */
  0x3c003346bbf80580ull,	/* nop                           ; mov tmuau, rf22 */
  0x64003006bbf8068bull,	/* nop                           ; fmul r0, rf26.l, rf11 */
  0x74003040f5f9868cull,	/* ftoin r0, r0                  ; fmul r1, rf26.h, rf12 */
  0x64003081f5f996cdull,	/* ftoin r1, r1                  ; fmul r2, rf27.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c0031817c8313c0ull,	/* shl r1, r1, rf15              ; nop */
  0x3c003180b6808000ull,	/* or r0, r0, r1                 ; nop */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3c00318bb6830440ull,	/* or tmud, r0, rf17             ; nop */
  0x3c003346bbf805c0ull,	/* nop                           ; mov tmuau, rf23 */
  0x3c003186bb815000ull,	/* tmuwt -                       ; nop */
  0x3c203186bb800000ull,	/* nop                           ; nop                         ; thrsw */
  0x3c003186bb800000ull,	/* nop                           ; nop */
  0x3c003186bb800000ull,	/* nop                           ; nop */
};
static const uint64_t scale4t_16[] = {
  0x3d807186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf1 */
  0x3d80f186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf3 */
  0x3d813186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf4 */
  0x3d817186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf5 */
  0x3d81b186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf6 */
  0x3d81f186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf7 */
  0x3d823186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf8 */
  0x3d827186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf9 */
  0x3d82b186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf10 */
  0x3d82f186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf11 */
  0x3d833186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf12 */
  0x3d837186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf13 */
  0x3d83b186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf14 */
  0x3d83f186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf15 */
  0x3d843186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf16 */
  0x3d847186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf17 */
  0x3c003186bb800000ull,	/* nop                           ; nop */
  0x3de031807c83e010ull,	/* shl r0, rf0, -16              ; nop */
  0x3de031807d83800cull,	/* shr r0, r0, 12                ; nop */
  0x3c003181bb802000ull,	/* eidx r1                       ; nop */
  0x3c00318038808000ull,	/* add r0, r0, r1                ; nop */
  0x3c00318078830040ull,	/* min r0, r0, rf1               ; nop */
  0x3de031817d83e010ull,	/* shr r1, rf0, -16              ; nop */
  0x3c00148238e06100ull,	/* add r2, rf4, r0               ; mov rf18, r0 */
  0x3c003182fc802000ull,	/* itof r2, r2                   ; nop */
  0x3de031820583a027ull,	/* fadd r2, r2, 0x3f000000       ; nop */
  0x540014c6bbc80180ull,	/* nop                           ; fmul rf19, r2, rf6 */
  0x3c0031807c83e48aull,	/* shl r0, rf18, rf10            ; nop */
  0x3c00219438830200ull,	/* add rf20, r0, rf8             ; nop */
  0x3de021957c839004ull,	/* shl rf21, r1, 4               ; nop */
  0x3de031833883e540ull,	/* add r3, rf21, 0               ; nop */
  0x3c003183788330c0ull,	/* min r3, r3, rf3               ; nop */
  0x0c00300238ede149ull,	/* add r2, rf5, r3               ; umul24 r0, r3, rf9 */
  0x3c003182fc802000ull,	/* itof r2, r2                   ; nop */
  0x3c00219638830500ull,	/* add rf22, r0, rf20            ; nop */
  0x3de031820583a027ull,	/* fadd r2, r2, 0x3f000000       ; nop */
  0x54003086bbc801c0ull,	/* nop                           ; fmul r2, r2, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbe80000ull,	/* nop                           ; mov tmut, r2 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3de031833883e541ull,	/* add r3, rf21, 1               ; nop */
  0x3c003183788330c0ull,	/* min r3, r3, rf3               ; nop */
  0x0c00300238ede149ull,	/* add r2, rf5, r3               ; umul24 r0, r3, rf9 */
  0x3c003182fc802000ull,	/* itof r2, r2                   ; nop */
  0x3c00219738830500ull,	/* add rf23, r0, rf20            ; nop */
  0x3de031820583a027ull,	/* fadd r2, r2, 0x3f000000       ; nop */
  0x54003086bbc801c0ull,	/* nop                           ; fmul r2, r2, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbe80000ull,	/* nop                           ; mov tmut, r2 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3c203186bb800000ull,	/* nop                           ; nop                         ; thrsw */
  0x3de021953883e542ull,	/* add rf21, rf21, 2             ; nop */
  0x3c003186bb800000ull,	/* nop                           ; nop */
  0x3c863186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf24 */
  0x3c867186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf25 */
  0x3c86b186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf26 */
  0x3c86f186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf27 */
  0x64003006bbf8060bull,	/* nop                           ; fmul r0, rf24.l, rf11 */
  0x74003040f5f9860cull,	/* ftoin r0, r0                  ; fmul r1, rf24.h, rf12 */
  0x64003081f5f9964dull,	/* ftoin r1, r1                  ; fmul r2, rf25.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c0031817c8313c0ull,	/* shl r1, r1, rf15              ; nop */
  0x3c003180b6808000ull,	/* or r0, r0, r1                 ; nop */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3c00318bb6830440ull,	/* or tmud, r0, rf17             ; nop */
  0x3c003346bbf80580ull,	/* nop                           ; mov tmuau, rf22 */
  0x64003006bbf8068bull,	/* nop                           ; fmul r0, rf26.l, rf11 */
  0x74003040f5f9868cull,	/* ftoin r0, r0                  ; fmul r1, rf26.h, rf12 */
  0x64003081f5f996cdull,	/* ftoin r1, r1                  ; fmul r2, rf27.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c0031817c8313c0ull,	/* shl r1, r1, rf15              ; nop */
  0x3c003180b6808000ull,	/* or r0, r0, r1                 ; nop */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3c00318bb6830440ull,	/* or tmud, r0, rf17             ; nop */
  0x3c003346bbf805c0ull,	/* nop                           ; mov tmuau, rf23 */
  0x3de031833883e540ull,	/* add r3, rf21, 0               ; nop */
  0x3c003183788330c0ull,	/* min r3, r3, rf3               ; nop */
  0x0c00300238ede149ull,	/* add r2, rf5, r3               ; umul24 r0, r3, rf9 */
  0x3c003182fc802000ull,	/* itof r2, r2                   ; nop */
  0x3c00219638830500ull,	/* add rf22, r0, rf20            ; nop */
  0x3de031820583a027ull,	/* fadd r2, r2, 0x3f000000       ; nop */
  0x54003086bbc801c0ull,	/* nop                           ; fmul r2, r2, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbe80000ull,	/* nop                           ; mov tmut, r2 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3de031833883e541ull,	/* add r3, rf21, 1               ; nop */
  0x3c003183788330c0ull,	/* min r3, r3, rf3               ; nop */
  0x0c00300238ede149ull,	/* add r2, rf5, r3               ; umul24 r0, r3, rf9 */
  0x3c003182fc802000ull,	/* itof r2, r2                   ; nop */
  0x3c00219738830500ull,	/* add rf23, r0, rf20            ; nop */
  0x3de031820583a027ull,	/* fadd r2, r2, 0x3f000000       ; nop */
  0x54003086bbc801c0ull,	/* nop                           ; fmul r2, r2, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbe80000ull,	/* nop                           ; mov tmut, r2 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3c203186bb800000ull,	/* nop                           ; nop                         ; thrsw */
  0x3de021953883e542ull,	/* add rf21, rf21, 2             ; nop */
  0x3c003186bb800000ull,	/* nop                           ; nop */
  0x3c863186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf24 */
  0x3c867186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf25 */
  0x3c86b186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf26 */
  0x3c86f186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf27 */
  0x64003006bbf8060bull,	/* nop                           ; fmul r0, rf24.l, rf11 */
  0x74003040f5f9860cull,	/* ftoin r0, r0                  ; fmul r1, rf24.h, rf12 */
  0x64003081f5f9964dull,	/* ftoin r1, r1                  ; fmul r2, rf25.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c0031817c8313c0ull,	/* shl r1, r1, rf15              ; nop */
  0x3c003180b6808000ull,	/* or r0, r0, r1                 ; nop */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3c00318bb6830440ull,	/* or tmud, r0, rf17             ; nop */
  0x3c003346bbf80580ull,	/* nop                           ; mov tmuau, rf22 */
  0x64003006bbf8068bull,	/* nop                           ; fmul r0, rf26.l, rf11 */
  0x74003040f5f9868cull,	/* ftoin r0, r0                  ; fmul r1, rf26.h, rf12 */
  0x64003081f5f996cdull,	/* ftoin r1, r1                  ; fmul r2, rf27.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c0031817c8313c0ull,	/* shl r1, r1, rf15              ; nop */
  0x3c003180b6808000ull,	/* or r0, r0, r1                 ; nop */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3c00318bb6830440ull,	/* or tmud, r0, rf17             ; nop */
  0x3c003346bbf805c0ull,	/* nop                           ; mov tmuau, rf23 */
  0x3de031833883e540ull,	/* add r3, rf21, 0               ; nop */
  0x3c003183788330c0ull,	/* min r3, r3, rf3               ; nop */
  0x0c00300238ede149ull,	/* add r2, rf5, r3               ; umul24 r0, r3, rf9 */
  0x3c003182fc802000ull,	/* itof r2, r2                   ; nop */
  0x3c00219638830500ull,	/* add rf22, r0, rf20            ; nop */
  0x3de031820583a027ull,	/* fadd r2, r2, 0x3f000000       ; nop */
  0x54003086bbc801c0ull,	/* nop                           ; fmul r2, r2, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbe80000ull,	/* nop                           ; mov tmut, r2 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3de031833883e541ull,	/* add r3, rf21, 1               ; nop */
  0x3c003183788330c0ull,	/* min r3, r3, rf3               ; nop */
  0x0c00300238ede149ull,	/* add r2, rf5, r3               ; umul24 r0, r3, rf9 */
  0x3c003182fc802000ull,	/* itof r2, r2                   ; nop */
  0x3c00219738830500ull,	/* add rf23, r0, rf20            ; nop */
  0x3de031820583a027ull,	/* fadd r2, r2, 0x3f000000       ; nop */
  0x54003086bbc801c0ull,	/* nop                           ; fmul r2, r2, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbe80000ull,	/* nop                           ; mov tmut, r2 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3c203186bb800000ull,	/* nop                           ; nop                         ; thrsw */
  0x3de021953883e542ull,	/* add rf21, rf21, 2             ; nop */
  0x3c003186bb800000ull,	/* nop                           ; nop */
  0x3c863186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf24 */
  0x3c867186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf25 */
  0x3c86b186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf26 */
  0x3c86f186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf27 */
  0x64003006bbf8060bull,	/* nop                           ; fmul r0, rf24.l, rf11 */
  0x74003040f5f9860cull,	/* ftoin r0, r0                  ; fmul r1, rf24.h, rf12 */
  0x64003081f5f9964dull,	/* ftoin r1, r1                  ; fmul r2, rf25.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c0031817c8313c0ull,	/* shl r1, r1, rf15              ; nop */
  0x3c003180b6808000ull,	/* or r0, r0, r1                 ; nop */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3c00318bb6830440ull,	/* or tmud, r0, rf17             ; nop */
  0x3c003346bbf80580ull,	/* nop                           ; mov tmuau, rf22 */
  0x64003006bbf8068bull,	/* nop                           ; fmul r0, rf26.l, rf11 */
  0x74003040f5f9868cull,	/* ftoin r0, r0                  ; fmul r1, rf26.h, rf12 */
  0x64003081f5f996cdull,	/* ftoin r1, r1                  ; fmul r2, rf27.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c0031817c8313c0ull,	/* shl r1, r1, rf15              ; nop */
  0x3c003180b6808000ull,	/* or r0, r0, r1                 ; nop */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3c00318bb6830440ull,	/* or tmud, r0, rf17             ; nop */
  0x3c003346bbf805c0ull,	/* nop                           ; mov tmuau, rf23 */
  0x3de031833883e540ull,	/* add r3, rf21, 0               ; nop */
  0x3c003183788330c0ull,	/* min r3, r3, rf3               ; nop */
  0x0c00300238ede149ull,	/* add r2, rf5, r3               ; umul24 r0, r3, rf9 */
  0x3c003182fc802000ull,	/* itof r2, r2                   ; nop */
  0x3c00219638830500ull,	/* add rf22, r0, rf20            ; nop */
  0x3de031820583a027ull,	/* fadd r2, r2, 0x3f000000       ; nop */
  0x54003086bbc801c0ull,	/* nop                           ; fmul r2, r2, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbe80000ull,	/* nop                           ; mov tmut, r2 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3de031833883e541ull,	/* add r3, rf21, 1               ; nop */
  0x3c003183788330c0ull,	/* min r3, r3, rf3               ; nop */
  0x0c00300238ede149ull,	/* add r2, rf5, r3               ; umul24 r0, r3, rf9 */
  0x3c003182fc802000ull,	/* itof r2, r2                   ; nop */
  0x3c00219738830500ull,	/* add rf23, r0, rf20            ; nop */
  0x3de031820583a027ull,	/* fadd r2, r2, 0x3f000000       ; nop */
  0x54003086bbc801c0ull,	/* nop                           ; fmul r2, r2, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbe80000ull,	/* nop                           ; mov tmut, r2 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3c203186bb800000ull,	/* nop                           ; nop                         ; thrsw */
  0x3de021953883e542ull,	/* add rf21, rf21, 2             ; nop */
  0x3c003186bb800000ull,	/* nop                           ; nop */
  0x3c863186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf24 */
  0x3c867186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf25 */
  0x3c86b186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf26 */
  0x3c86f186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf27 */
  0x64003006bbf8060bull,	/* nop                           ; fmul r0, rf24.l, rf11 */
  0x74003040f5f9860cull,	/* ftoin r0, r0                  ; fmul r1, rf24.h, rf12 */
  0x64003081f5f9964dull,	/* ftoin r1, r1                  ; fmul r2, rf25.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c0031817c8313c0ull,	/* shl r1, r1, rf15              ; nop */
  0x3c003180b6808000ull,	/* or r0, r0, r1                 ; nop */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3c00318bb6830440ull,	/* or tmud, r0, rf17             ; nop */
  0x3c003346bbf80580ull,	/* nop                           ; mov tmuau, rf22 */
  0x64003006bbf8068bull,	/* nop                           ; fmul r0, rf26.l, rf11 */
  0x74003040f5f9868cull,	/* ftoin r0, r0                  ; fmul r1, rf26.h, rf12 */
  0x64003081f5f996cdull,	/* ftoin r1, r1                  ; fmul r2, rf27.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c0031817c8313c0ull,	/* shl r1, r1, rf15              ; nop */
  0x3c003180b6808000ull,	/* or r0, r0, r1                 ; nop */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3c00318bb6830440ull,	/* or tmud, r0, rf17             ; nop */
  0x3c003346bbf805c0ull,	/* nop                           ; mov tmuau, rf23 */
  0x3de031833883e540ull,	/* add r3, rf21, 0               ; nop */
  0x3c003183788330c0ull,	/* min r3, r3, rf3               ; nop */
  0x0c00300238ede149ull,	/* add r2, rf5, r3               ; umul24 r0, r3, rf9 */
  0x3c003182fc802000ull,	/* itof r2, r2                   ; nop */
  0x3c00219638830500ull,	/* add rf22, r0, rf20            ; nop */
  0x3de031820583a027ull,	/* fadd r2, r2, 0x3f000000       ; nop */
  0x54003086bbc801c0ull,	/* nop                           ; fmul r2, r2, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbe80000ull,	/* nop                           ; mov tmut, r2 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3de031833883e541ull,	/* add r3, rf21, 1               ; nop */
  0x3c003183788330c0ull,	/* min r3, r3, rf3               ; nop */
  0x0c00300238ede149ull,	/* add r2, rf5, r3               ; umul24 r0, r3, rf9 */
  0x3c003182fc802000ull,	/* itof r2, r2                   ; nop */
  0x3c00219738830500ull,	/* add rf23, r0, rf20            ; nop */
  0x3de031820583a027ull,	/* fadd r2, r2, 0x3f000000       ; nop */
  0x54003086bbc801c0ull,	/* nop                           ; fmul r2, r2, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbe80000ull,	/* nop                           ; mov tmut, r2 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3c203186bb800000ull,	/* nop                           ; nop                         ; thrsw */
  0x3de021953883e542ull,	/* add rf21, rf21, 2             ; nop */
  0x3c003186bb800000ull,	/* nop                           ; nop */
  0x3c863186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf24 */
  0x3c867186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf25 */
  0x3c86b186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf26 */
  0x3c86f186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf27 */
  0x64003006bbf8060bull,	/* nop                           ; fmul r0, rf24.l, rf11 */
  0x74003040f5f9860cull,	/* ftoin r0, r0                  ; fmul r1, rf24.h, rf12 */
  0x64003081f5f9964dull,	/* ftoin r1, r1                  ; fmul r2, rf25.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c0031817c8313c0ull,	/* shl r1, r1, rf15              ; nop */
  0x3c003180b6808000ull,	/* or r0, r0, r1                 ; nop */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3c00318bb6830440ull,	/* or tmud, r0, rf17             ; nop */
  0x3c003346bbf80580ull,	/* nop                           ; mov tmuau, rf22 */
  0x64003006bbf8068bull,	/* nop                           ; fmul r0, rf26.l, rf11 */
  0x74003040f5f9868cull,	/* ftoin r0, r0                  ; fmul r1, rf26.h, rf12 */
  0x64003081f5f996cdull,	/* ftoin r1, r1                  ; fmul r2, rf27.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c0031817c8313c0ull,	/* shl r1, r1, rf15              ; nop */
  0x3c003180b6808000ull,	/* or r0, r0, r1                 ; nop */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3c00318bb6830440ull,	/* or tmud, r0, rf17             ; nop */
  0x3c003346bbf805c0ull,	/* nop                           ; mov tmuau, rf23 */
  0x3de031833883e540ull,	/* add r3, rf21, 0               ; nop */
  0x3c003183788330c0ull,	/* min r3, r3, rf3               ; nop */
  0x0c00300238ede149ull,	/* add r2, rf5, r3               ; umul24 r0, r3, rf9 */
  0x3c003182fc802000ull,	/* itof r2, r2                   ; nop */
  0x3c00219638830500ull,	/* add rf22, r0, rf20            ; nop */
  0x3de031820583a027ull,	/* fadd r2, r2, 0x3f000000       ; nop */
  0x54003086bbc801c0ull,	/* nop                           ; fmul r2, r2, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbe80000ull,	/* nop                           ; mov tmut, r2 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3de031833883e541ull,	/* add r3, rf21, 1               ; nop */
  0x3c003183788330c0ull,	/* min r3, r3, rf3               ; nop */
  0x0c00300238ede149ull,	/* add r2, rf5, r3               ; umul24 r0, r3, rf9 */
  0x3c003182fc802000ull,	/* itof r2, r2                   ; nop */
  0x3c00219738830500ull,	/* add rf23, r0, rf20            ; nop */
  0x3de031820583a027ull,	/* fadd r2, r2, 0x3f000000       ; nop */
  0x54003086bbc801c0ull,	/* nop                           ; fmul r2, r2, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbe80000ull,	/* nop                           ; mov tmut, r2 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3c203186bb800000ull,	/* nop                           ; nop                         ; thrsw */
  0x3de021953883e542ull,	/* add rf21, rf21, 2             ; nop */
  0x3c003186bb800000ull,	/* nop                           ; nop */
  0x3c863186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf24 */
  0x3c867186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf25 */
  0x3c86b186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf26 */
  0x3c86f186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf27 */
  0x64003006bbf8060bull,	/* nop                           ; fmul r0, rf24.l, rf11 */
  0x74003040f5f9860cull,	/* ftoin r0, r0                  ; fmul r1, rf24.h, rf12 */
  0x64003081f5f9964dull,	/* ftoin r1, r1                  ; fmul r2, rf25.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c0031817c8313c0ull,	/* shl r1, r1, rf15              ; nop */
  0x3c003180b6808000ull,	/* or r0, r0, r1                 ; nop */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3c00318bb6830440ull,	/* or tmud, r0, rf17             ; nop */
  0x3c003346bbf80580ull,	/* nop                           ; mov tmuau, rf22 */
  0x64003006bbf8068bull,	/* nop                           ; fmul r0, rf26.l, rf11 */
  0x74003040f5f9868cull,	/* ftoin r0, r0                  ; fmul r1, rf26.h, rf12 */
  0x64003081f5f996cdull,	/* ftoin r1, r1                  ; fmul r2, rf27.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c0031817c8313c0ull,	/* shl r1, r1, rf15              ; nop */
  0x3c003180b6808000ull,	/* or r0, r0, r1                 ; nop */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3c00318bb6830440ull,	/* or tmud, r0, rf17             ; nop */
  0x3c003346bbf805c0ull,	/* nop                           ; mov tmuau, rf23 */
  0x3de031833883e540ull,	/* add r3, rf21, 0               ; nop */
  0x3c003183788330c0ull,	/* min r3, r3, rf3               ; nop */
  0x0c00300238ede149ull,	/* add r2, rf5, r3               ; umul24 r0, r3, rf9 */
  0x3c003182fc802000ull,	/* itof r2, r2                   ; nop */
  0x3c00219638830500ull,	/* add rf22, r0, rf20            ; nop */
  0x3de031820583a027ull,	/* fadd r2, r2, 0x3f000000       ; nop */
  0x54003086bbc801c0ull,	/* nop                           ; fmul r2, r2, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbe80000ull,	/* nop                           ; mov tmut, r2 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3de031833883e541ull,	/* add r3, rf21, 1               ; nop */
  0x3c003183788330c0ull,	/* min r3, r3, rf3               ; nop */
  0x0c00300238ede149ull,	/* add r2, rf5, r3               ; umul24 r0, r3, rf9 */
  0x3c003182fc802000ull,	/* itof r2, r2                   ; nop */
  0x3c00219738830500ull,	/* add rf23, r0, rf20            ; nop */
  0x3de031820583a027ull,	/* fadd r2, r2, 0x3f000000       ; nop */
  0x54003086bbc801c0ull,	/* nop                           ; fmul r2, r2, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbe80000ull,	/* nop                           ; mov tmut, r2 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3c203186bb800000ull,	/* nop                           ; nop                         ; thrsw */
  0x3de021953883e542ull,	/* add rf21, rf21, 2             ; nop */
  0x3c003186bb800000ull,	/* nop                           ; nop */
  0x3c863186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf24 */
  0x3c867186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf25 */
  0x3c86b186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf26 */
  0x3c86f186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf27 */
  0x64003006bbf8060bull,	/* nop                           ; fmul r0, rf24.l, rf11 */
  0x74003040f5f9860cull,	/* ftoin r0, r0                  ; fmul r1, rf24.h, rf12 */
  0x64003081f5f9964dull,	/* ftoin r1, r1                  ; fmul r2, rf25.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c0031817c8313c0ull,	/* shl r1, r1, rf15              ; nop */
  0x3c003180b6808000ull,	/* or r0, r0, r1                 ; nop */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3c00318bb6830440ull,	/* or tmud, r0, rf17             ; nop */
  0x3c003346bbf80580ull,	/* nop                           ; mov tmuau, rf22 */
  0x64003006bbf8068bull,	/* nop                           ; fmul r0, rf26.l, rf11 */
  0x74003040f5f9868cull,	/* ftoin r0, r0                  ; fmul r1, rf26.h, rf12 */
  0x64003081f5f996cdull,	/* ftoin r1, r1                  ; fmul r2, rf27.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c0031817c8313c0ull,	/* shl r1, r1, rf15              ; nop */
  0x3c003180b6808000ull,	/* or r0, r0, r1                 ; nop */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3c00318bb6830440ull,	/* or tmud, r0, rf17             ; nop */
  0x3c003346bbf805c0ull,	/* nop                           ; mov tmuau, rf23 */
  0x3de031833883e540ull,	/* add r3, rf21, 0               ; nop */
  0x3c003183788330c0ull,	/* min r3, r3, rf3               ; nop */
  0x0c00300238ede149ull,	/* add r2, rf5, r3               ; umul24 r0, r3, rf9 */
  0x3c003182fc802000ull,	/* itof r2, r2                   ; nop */
  0x3c00219638830500ull,	/* add rf22, r0, rf20            ; nop */
  0x3de031820583a027ull,	/* fadd r2, r2, 0x3f000000       ; nop */
  0x54003086bbc801c0ull,	/* nop                           ; fmul r2, r2, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbe80000ull,	/* nop                           ; mov tmut, r2 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3de031833883e541ull,	/* add r3, rf21, 1               ; nop */
  0x3c003183788330c0ull,	/* min r3, r3, rf3               ; nop */
  0x0c00300238ede149ull,	/* add r2, rf5, r3               ; umul24 r0, r3, rf9 */
  0x3c003182fc802000ull,	/* itof r2, r2                   ; nop */
  0x3c00219738830500ull,	/* add rf23, r0, rf20            ; nop */
  0x3de031820583a027ull,	/* fadd r2, r2, 0x3f000000       ; nop */
  0x54003086bbc801c0ull,	/* nop                           ; fmul r2, r2, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbe80000ull,	/* nop                           ; mov tmut, r2 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3c203186bb800000ull,	/* nop                           ; nop                         ; thrsw */
  0x3c203186bb800000ull,	/* nop                           ; nop                         ; thrsw */
  0x3de021953883e542ull,	/* add rf21, rf21, 2             ; nop */
  0x3c863186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf24 */
  0x3c867186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf25 */
  0x3c86b186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf26 */
  0x3c86f186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf27 */
  0x64003006bbf8060bull,	/* nop                           ; fmul r0, rf24.l, rf11 */
  0x74003040f5f9860cull,	/* ftoin r0, r0                  ; fmul r1, rf24.h, rf12 */
  0x64003081f5f9964dull,	/* ftoin r1, r1                  ; fmul r2, rf25.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c0031817c8313c0ull,	/* shl r1, r1, rf15              ; nop */
  0x3c003180b6808000ull,	/* or r0, r0, r1                 ; nop */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3c00318bb6830440ull,	/* or tmud, r0, rf17             ; nop */
  0x3c003346bbf80580ull,	/* nop                           ; mov tmuau, rf22 */
  0x64003006bbf8068bull,	/* nop                           ; fmul r0, rf26.l, rf11 */
  0x74003040f5f9868cull,	/* ftoin r0, r0                  ; fmul r1, rf26.h, rf12 */
  0x64003081f5f996cdull,	/* ftoin r1, r1                  ; fmul r2, rf27.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c0031817c8313c0ull,	/* shl r1, r1, rf15              ; nop */
  0x3c003180b6808000ull,	/* or r0, r0, r1                 ; nop */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3c00318bb6830440ull,	/* or tmud, r0, rf17             ; nop */
  0x3c003346bbf805c0ull,	/* nop                           ; mov tmuau, rf23 */
  0x3c003186bb815000ull,	/* tmuwt -                       ; nop */
  0x3c203186bb800000ull,	/* nop                           ; nop                         ; thrsw */
  0x3c003186bb800000ull,	/* nop                           ; nop */
  0x3c003186bb800000ull,	/* nop                           ; nop */
};
static const uint64_t scale4t_32[] = {
  0x3d807186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf1 */
  0x3d80f186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf3 */
  0x3d813186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf4 */
  0x3d817186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf5 */
  0x3d81b186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf6 */
  0x3d81f186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf7 */
  0x3d823186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf8 */
  0x3d827186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf9 */
  0x3d82b186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf10 */
  0x3d82f186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf11 */
  0x3d833186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf12 */
  0x3d837186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf13 */
  0x3d83b186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf14 */
  0x3d83f186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf15 */
  0x3d843186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf16 */
  0x3d847186bb800000ull,	/* nop                           ; nop                         ; ldunifrf.rf17 */
  0x3c003186bb800000ull,	/* nop                           ; nop */
  0x3de031807c83e010ull,	/* shl r0, rf0, -16              ; nop */
  0x3de031807d83800cull,	/* shr r0, r0, 12                ; nop */
  0x3c003181bb802000ull,	/* eidx r1                       ; nop */
  0x3c00318038808000ull,	/* add r0, r0, r1                ; nop */
  0x3c00318078830040ull,	/* min r0, r0, rf1               ; nop */
  0x3de031817d83e010ull,	/* shr r1, rf0, -16              ; nop */
  0x3c00148238e06100ull,	/* add r2, rf4, r0               ; mov rf18, r0 */
  0x3c003182fc802000ull,	/* itof r2, r2                   ; nop */
  0x3de031820583a027ull,	/* fadd r2, r2, 0x3f000000       ; nop */
  0x540014c6bbc80180ull,	/* nop                           ; fmul rf19, r2, rf6 */
  0x3c0031807c83e48aull,	/* shl r0, rf18, rf10            ; nop */
  0x3c00219438830200ull,	/* add rf20, r0, rf8             ; nop */
  0x3de021957c839005ull,	/* shl rf21, r1, 5               ; nop */
  0x3de031833883e540ull,	/* add r3, rf21, 0               ; nop */
  0x3c003183788330c0ull,	/* min r3, r3, rf3               ; nop */
  0x0c00300238ede149ull,	/* add r2, rf5, r3               ; umul24 r0, r3, rf9 */
  0x3c003182fc802000ull,	/* itof r2, r2                   ; nop */
  0x3c00219638830500ull,	/* add rf22, r0, rf20            ; nop */
  0x3de031820583a027ull,	/* fadd r2, r2, 0x3f000000       ; nop */
  0x54003086bbc801c0ull,	/* nop                           ; fmul r2, r2, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbe80000ull,	/* nop                           ; mov tmut, r2 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3de031833883e541ull,	/* add r3, rf21, 1               ; nop */
  0x3c003183788330c0ull,	/* min r3, r3, rf3               ; nop */
  0x0c00300238ede149ull,	/* add r2, rf5, r3               ; umul24 r0, r3, rf9 */
  0x3c003182fc802000ull,	/* itof r2, r2                   ; nop */
  0x3c00219738830500ull,	/* add rf23, r0, rf20            ; nop */
  0x3de031820583a027ull,	/* fadd r2, r2, 0x3f000000       ; nop */
  0x54003086bbc801c0ull,	/* nop                           ; fmul r2, r2, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbe80000ull,	/* nop                           ; mov tmut, r2 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3c203186bb800000ull,	/* nop                           ; nop                         ; thrsw */
  0x3de021953883e542ull,	/* add rf21, rf21, 2             ; nop */
  0x3c003186bb800000ull,	/* nop                           ; nop */
  0x3c863186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf24 */
  0x3c867186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf25 */
  0x3c86b186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf26 */
  0x3c86f186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf27 */
  0x64003006bbf8060bull,	/* nop                           ; fmul r0, rf24.l, rf11 */
  0x74003040f5f9860cull,	/* ftoin r0, r0                  ; fmul r1, rf24.h, rf12 */
  0x64003081f5f9964dull,	/* ftoin r1, r1                  ; fmul r2, rf25.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c0031817c8313c0ull,	/* shl r1, r1, rf15              ; nop */
  0x3c003180b6808000ull,	/* or r0, r0, r1                 ; nop */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3c00318bb6830440ull,	/* or tmud, r0, rf17             ; nop */
  0x3c003346bbf80580ull,	/* nop                           ; mov tmuau, rf22 */
  0x64003006bbf8068bull,	/* nop                           ; fmul r0, rf26.l, rf11 */
  0x74003040f5f9868cull,	/* ftoin r0, r0                  ; fmul r1, rf26.h, rf12 */
  0x64003081f5f996cdull,	/* ftoin r1, r1                  ; fmul r2, rf27.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c0031817c8313c0ull,	/* shl r1, r1, rf15              ; nop */
  0x3c003180b6808000ull,	/* or r0, r0, r1                 ; nop */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3c00318bb6830440ull,	/* or tmud, r0, rf17             ; nop */
  0x3c003346bbf805c0ull,	/* nop                           ; mov tmuau, rf23 */
  0x3de031833883e540ull,	/* add r3, rf21, 0               ; nop */
  0x3c003183788330c0ull,	/* min r3, r3, rf3               ; nop */
  0x0c00300238ede149ull,	/* add r2, rf5, r3               ; umul24 r0, r3, rf9 */
  0x3c003182fc802000ull,	/* itof r2, r2                   ; nop */
  0x3c00219638830500ull,	/* add rf22, r0, rf20            ; nop */
  0x3de031820583a027ull,	/* fadd r2, r2, 0x3f000000       ; nop */
  0x54003086bbc801c0ull,	/* nop                           ; fmul r2, r2, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbe80000ull,	/* nop                           ; mov tmut, r2 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3de031833883e541ull,	/* add r3, rf21, 1               ; nop */
  0x3c003183788330c0ull,	/* min r3, r3, rf3               ; nop */
  0x0c00300238ede149ull,	/* add r2, rf5, r3               ; umul24 r0, r3, rf9 */
  0x3c003182fc802000ull,	/* itof r2, r2                   ; nop */
  0x3c00219738830500ull,	/* add rf23, r0, rf20            ; nop */
  0x3de031820583a027ull,	/* fadd r2, r2, 0x3f000000       ; nop */
  0x54003086bbc801c0ull,	/* nop                           ; fmul r2, r2, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbe80000ull,	/* nop                           ; mov tmut, r2 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3c203186bb800000ull,	/* nop                           ; nop                         ; thrsw */
  0x3de021953883e542ull,	/* add rf21, rf21, 2             ; nop */
  0x3c003186bb800000ull,	/* nop                           ; nop */
  0x3c863186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf24 */
  0x3c867186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf25 */
  0x3c86b186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf26 */
  0x3c86f186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf27 */
  0x64003006bbf8060bull,	/* nop                           ; fmul r0, rf24.l, rf11 */
  0x74003040f5f9860cull,	/* ftoin r0, r0                  ; fmul r1, rf24.h, rf12 */
  0x64003081f5f9964dull,	/* ftoin r1, r1                  ; fmul r2, rf25.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c0031817c8313c0ull,	/* shl r1, r1, rf15              ; nop */
  0x3c003180b6808000ull,	/* or r0, r0, r1                 ; nop */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3c00318bb6830440ull,	/* or tmud, r0, rf17             ; nop */
  0x3c003346bbf80580ull,	/* nop                           ; mov tmuau, rf22 */
  0x64003006bbf8068bull,	/* nop                           ; fmul r0, rf26.l, rf11 */
  0x74003040f5f9868cull,	/* ftoin r0, r0                  ; fmul r1, rf26.h, rf12 */
  0x64003081f5f996cdull,	/* ftoin r1, r1                  ; fmul r2, rf27.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c0031817c8313c0ull,	/* shl r1, r1, rf15              ; nop */
  0x3c003180b6808000ull,	/* or r0, r0, r1                 ; nop */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3c00318bb6830440ull,	/* or tmud, r0, rf17             ; nop */
  0x3c003346bbf805c0ull,	/* nop                           ; mov tmuau, rf23 */
  0x3de031833883e540ull,	/* add r3, rf21, 0               ; nop */
  0x3c003183788330c0ull,	/* min r3, r3, rf3               ; nop */
  0x0c00300238ede149ull,	/* add r2, rf5, r3               ; umul24 r0, r3, rf9 */
  0x3c003182fc802000ull,	/* itof r2, r2                   ; nop */
  0x3c00219638830500ull,	/* add rf22, r0, rf20            ; nop */
  0x3de031820583a027ull,	/* fadd r2, r2, 0x3f000000       ; nop */
  0x54003086bbc801c0ull,	/* nop                           ; fmul r2, r2, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbe80000ull,	/* nop                           ; mov tmut, r2 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3de031833883e541ull,	/* add r3, rf21, 1               ; nop */
  0x3c003183788330c0ull,	/* min r3, r3, rf3               ; nop */
  0x0c00300238ede149ull,	/* add r2, rf5, r3               ; umul24 r0, r3, rf9 */
  0x3c003182fc802000ull,	/* itof r2, r2                   ; nop */
  0x3c00219738830500ull,	/* add rf23, r0, rf20            ; nop */
  0x3de031820583a027ull,	/* fadd r2, r2, 0x3f000000       ; nop */
  0x54003086bbc801c0ull,	/* nop                           ; fmul r2, r2, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbe80000ull,	/* nop                           ; mov tmut, r2 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3c203186bb800000ull,	/* nop                           ; nop                         ; thrsw */
  0x3de021953883e542ull,	/* add rf21, rf21, 2             ; nop */
  0x3c003186bb800000ull,	/* nop                           ; nop */
  0x3c863186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf24 */
  0x3c867186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf25 */
  0x3c86b186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf26 */
  0x3c86f186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf27 */
  0x64003006bbf8060bull,	/* nop                           ; fmul r0, rf24.l, rf11 */
  0x74003040f5f9860cull,	/* ftoin r0, r0                  ; fmul r1, rf24.h, rf12 */
  0x64003081f5f9964dull,	/* ftoin r1, r1                  ; fmul r2, rf25.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c0031817c8313c0ull,	/* shl r1, r1, rf15              ; nop */
  0x3c003180b6808000ull,	/* or r0, r0, r1                 ; nop */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3c00318bb6830440ull,	/* or tmud, r0, rf17             ; nop */
  0x3c003346bbf80580ull,	/* nop                           ; mov tmuau, rf22 */
  0x64003006bbf8068bull,	/* nop                           ; fmul r0, rf26.l, rf11 */
  0x74003040f5f9868cull,	/* ftoin r0, r0                  ; fmul r1, rf26.h, rf12 */
  0x64003081f5f996cdull,	/* ftoin r1, r1                  ; fmul r2, rf27.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c0031817c8313c0ull,	/* shl r1, r1, rf15              ; nop */
  0x3c003180b6808000ull,	/* or r0, r0, r1                 ; nop */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3c00318bb6830440ull,	/* or tmud, r0, rf17             ; nop */
  0x3c003346bbf805c0ull,	/* nop                           ; mov tmuau, rf23 */
  0x3de031833883e540ull,	/* add r3, rf21, 0               ; nop */
  0x3c003183788330c0ull,	/* min r3, r3, rf3               ; nop */
  0x0c00300238ede149ull,	/* add r2, rf5, r3               ; umul24 r0, r3, rf9 */
  0x3c003182fc802000ull,	/* itof r2, r2                   ; nop */
  0x3c00219638830500ull,	/* add rf22, r0, rf20            ; nop */
  0x3de031820583a027ull,	/* fadd r2, r2, 0x3f000000       ; nop */
  0x54003086bbc801c0ull,	/* nop                           ; fmul r2, r2, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbe80000ull,	/* nop                           ; mov tmut, r2 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3de031833883e541ull,	/* add r3, rf21, 1               ; nop */
  0x3c003183788330c0ull,	/* min r3, r3, rf3               ; nop */
  0x0c00300238ede149ull,	/* add r2, rf5, r3               ; umul24 r0, r3, rf9 */
  0x3c003182fc802000ull,	/* itof r2, r2                   ; nop */
  0x3c00219738830500ull,	/* add rf23, r0, rf20            ; nop */
  0x3de031820583a027ull,	/* fadd r2, r2, 0x3f000000       ; nop */
  0x54003086bbc801c0ull,	/* nop                           ; fmul r2, r2, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbe80000ull,	/* nop                           ; mov tmut, r2 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3c203186bb800000ull,	/* nop                           ; nop                         ; thrsw */
  0x3de021953883e542ull,	/* add rf21, rf21, 2             ; nop */
  0x3c003186bb800000ull,	/* nop                           ; nop */
  0x3c863186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf24 */
  0x3c867186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf25 */
  0x3c86b186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf26 */
  0x3c86f186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf27 */
  0x64003006bbf8060bull,	/* nop                           ; fmul r0, rf24.l, rf11 */
  0x74003040f5f9860cull,	/* ftoin r0, r0                  ; fmul r1, rf24.h, rf12 */
  0x64003081f5f9964dull,	/* ftoin r1, r1                  ; fmul r2, rf25.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c0031817c8313c0ull,	/* shl r1, r1, rf15              ; nop */
  0x3c003180b6808000ull,	/* or r0, r0, r1                 ; nop */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3c00318bb6830440ull,	/* or tmud, r0, rf17             ; nop */
  0x3c003346bbf80580ull,	/* nop                           ; mov tmuau, rf22 */
  0x64003006bbf8068bull,	/* nop                           ; fmul r0, rf26.l, rf11 */
  0x74003040f5f9868cull,	/* ftoin r0, r0                  ; fmul r1, rf26.h, rf12 */
  0x64003081f5f996cdull,	/* ftoin r1, r1                  ; fmul r2, rf27.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c0031817c8313c0ull,	/* shl r1, r1, rf15              ; nop */
  0x3c003180b6808000ull,	/* or r0, r0, r1                 ; nop */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3c00318bb6830440ull,	/* or tmud, r0, rf17             ; nop */
  0x3c003346bbf805c0ull,	/* nop                           ; mov tmuau, rf23 */
  0x3de031833883e540ull,	/* add r3, rf21, 0               ; nop */
  0x3c003183788330c0ull,	/* min r3, r3, rf3               ; nop */
  0x0c00300238ede149ull,	/* add r2, rf5, r3               ; umul24 r0, r3, rf9 */
  0x3c003182fc802000ull,	/* itof r2, r2                   ; nop */
  0x3c00219638830500ull,	/* add rf22, r0, rf20            ; nop */
  0x3de031820583a027ull,	/* fadd r2, r2, 0x3f000000       ; nop */
  0x54003086bbc801c0ull,	/* nop                           ; fmul r2, r2, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbe80000ull,	/* nop                           ; mov tmut, r2 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3de031833883e541ull,	/* add r3, rf21, 1               ; nop */
  0x3c003183788330c0ull,	/* min r3, r3, rf3               ; nop */
  0x0c00300238ede149ull,	/* add r2, rf5, r3               ; umul24 r0, r3, rf9 */
  0x3c003182fc802000ull,	/* itof r2, r2                   ; nop */
  0x3c00219738830500ull,	/* add rf23, r0, rf20            ; nop */
  0x3de031820583a027ull,	/* fadd r2, r2, 0x3f000000       ; nop */
  0x54003086bbc801c0ull,	/* nop                           ; fmul r2, r2, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbe80000ull,	/* nop                           ; mov tmut, r2 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3c203186bb800000ull,	/* nop                           ; nop                         ; thrsw */
  0x3de021953883e542ull,	/* add rf21, rf21, 2             ; nop */
  0x3c003186bb800000ull,	/* nop                           ; nop */
  0x3c863186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf24 */
  0x3c867186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf25 */
  0x3c86b186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf26 */
  0x3c86f186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf27 */
  0x64003006bbf8060bull,	/* nop                           ; fmul r0, rf24.l, rf11 */
  0x74003040f5f9860cull,	/* ftoin r0, r0                  ; fmul r1, rf24.h, rf12 */
  0x64003081f5f9964dull,	/* ftoin r1, r1                  ; fmul r2, rf25.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c0031817c8313c0ull,	/* shl r1, r1, rf15              ; nop */
  0x3c003180b6808000ull,	/* or r0, r0, r1                 ; nop */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3c00318bb6830440ull,	/* or tmud, r0, rf17             ; nop */
  0x3c003346bbf80580ull,	/* nop                           ; mov tmuau, rf22 */
  0x64003006bbf8068bull,	/* nop                           ; fmul r0, rf26.l, rf11 */
  0x74003040f5f9868cull,	/* ftoin r0, r0                  ; fmul r1, rf26.h, rf12 */
  0x64003081f5f996cdull,	/* ftoin r1, r1                  ; fmul r2, rf27.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c0031817c8313c0ull,	/* shl r1, r1, rf15              ; nop */
  0x3c003180b6808000ull,	/* or r0, r0, r1                 ; nop */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3c00318bb6830440ull,	/* or tmud, r0, rf17             ; nop */
  0x3c003346bbf805c0ull,	/* nop                           ; mov tmuau, rf23 */
  0x3de031833883e540ull,	/* add r3, rf21, 0               ; nop */
  0x3c003183788330c0ull,	/* min r3, r3, rf3               ; nop */
  0x0c00300238ede149ull,	/* add r2, rf5, r3               ; umul24 r0, r3, rf9 */
  0x3c003182fc802000ull,	/* itof r2, r2                   ; nop */
  0x3c00219638830500ull,	/* add rf22, r0, rf20            ; nop */
  0x3de031820583a027ull,	/* fadd r2, r2, 0x3f000000       ; nop */
  0x54003086bbc801c0ull,	/* nop                           ; fmul r2, r2, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbe80000ull,	/* nop                           ; mov tmut, r2 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3de031833883e541ull,	/* add r3, rf21, 1               ; nop */
  0x3c003183788330c0ull,	/* min r3, r3, rf3               ; nop */
  0x0c00300238ede149ull,	/* add r2, rf5, r3               ; umul24 r0, r3, rf9 */
  0x3c003182fc802000ull,	/* itof r2, r2                   ; nop */
  0x3c00219738830500ull,	/* add rf23, r0, rf20            ; nop */
  0x3de031820583a027ull,	/* fadd r2, r2, 0x3f000000       ; nop */
  0x54003086bbc801c0ull,	/* nop                           ; fmul r2, r2, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbe80000ull,	/* nop                           ; mov tmut, r2 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3c203186bb800000ull,	/* nop                           ; nop                         ; thrsw */
  0x3de021953883e542ull,	/* add rf21, rf21, 2             ; nop */
  0x3c003186bb800000ull,	/* nop                           ; nop */
  0x3c863186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf24 */
  0x3c867186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf25 */
  0x3c86b186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf26 */
  0x3c86f186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf27 */
  0x64003006bbf8060bull,	/* nop                           ; fmul r0, rf24.l, rf11 */
  0x74003040f5f9860cull,	/* ftoin r0, r0                  ; fmul r1, rf24.h, rf12 */
  0x64003081f5f9964dull,	/* ftoin r1, r1                  ; fmul r2, rf25.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c0031817c8313c0ull,	/* shl r1, r1, rf15              ; nop */
  0x3c003180b6808000ull,	/* or r0, r0, r1                 ; nop */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3c00318bb6830440ull,	/* or tmud, r0, rf17             ; nop */
  0x3c003346bbf80580ull,	/* nop                           ; mov tmuau, rf22 */
  0x64003006bbf8068bull,	/* nop                           ; fmul r0, rf26.l, rf11 */
  0x74003040f5f9868cull,	/* ftoin r0, r0                  ; fmul r1, rf26.h, rf12 */
  0x64003081f5f996cdull,	/* ftoin r1, r1                  ; fmul r2, rf27.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c0031817c8313c0ull,	/* shl r1, r1, rf15              ; nop */
  0x3c003180b6808000ull,	/* or r0, r0, r1                 ; nop */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3c00318bb6830440ull,	/* or tmud, r0, rf17             ; nop */
  0x3c003346bbf805c0ull,	/* nop                           ; mov tmuau, rf23 */
  0x3de031833883e540ull,	/* add r3, rf21, 0               ; nop */
  0x3c003183788330c0ull,	/* min r3, r3, rf3               ; nop */
  0x0c00300238ede149ull,	/* add r2, rf5, r3               ; umul24 r0, r3, rf9 */
  0x3c003182fc802000ull,	/* itof r2, r2                   ; nop */
  0x3c00219638830500ull,	/* add rf22, r0, rf20            ; nop */
  0x3de031820583a027ull,	/* fadd r2, r2, 0x3f000000       ; nop */
  0x54003086bbc801c0ull,	/* nop                           ; fmul r2, r2, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbe80000ull,	/* nop                           ; mov tmut, r2 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3de031833883e541ull,	/* add r3, rf21, 1               ; nop */
  0x3c003183788330c0ull,	/* min r3, r3, rf3               ; nop */
  0x0c00300238ede149ull,	/* add r2, rf5, r3               ; umul24 r0, r3, rf9 */
  0x3c003182fc802000ull,	/* itof r2, r2                   ; nop */
  0x3c00219738830500ull,	/* add rf23, r0, rf20            ; nop */
  0x3de031820583a027ull,	/* fadd r2, r2, 0x3f000000       ; nop */
  0x54003086bbc801c0ull,	/* nop                           ; fmul r2, r2, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbe80000ull,	/* nop                           ; mov tmut, r2 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3c203186bb800000ull,	/* nop                           ; nop                         ; thrsw */
  0x3de021953883e542ull,	/* add rf21, rf21, 2             ; nop */
  0x3c003186bb800000ull,	/* nop                           ; nop */
  0x3c863186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf24 */
  0x3c867186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf25 */
  0x3c86b186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf26 */
  0x3c86f186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf27 */
  0x64003006bbf8060bull,	/* nop                           ; fmul r0, rf24.l, rf11 */
  0x74003040f5f9860cull,	/* ftoin r0, r0                  ; fmul r1, rf24.h, rf12 */
  0x64003081f5f9964dull,	/* ftoin r1, r1                  ; fmul r2, rf25.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c0031817c8313c0ull,	/* shl r1, r1, rf15              ; nop */
  0x3c003180b6808000ull,	/* or r0, r0, r1                 ; nop */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3c00318bb6830440ull,	/* or tmud, r0, rf17             ; nop */
  0x3c003346bbf80580ull,	/* nop                           ; mov tmuau, rf22 */
  0x64003006bbf8068bull,	/* nop                           ; fmul r0, rf26.l, rf11 */
  0x74003040f5f9868cull,	/* ftoin r0, r0                  ; fmul r1, rf26.h, rf12 */
  0x64003081f5f996cdull,	/* ftoin r1, r1                  ; fmul r2, rf27.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c0031817c8313c0ull,	/* shl r1, r1, rf15              ; nop */
  0x3c003180b6808000ull,	/* or r0, r0, r1                 ; nop */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3c00318bb6830440ull,	/* or tmud, r0, rf17             ; nop */
  0x3c003346bbf805c0ull,	/* nop                           ; mov tmuau, rf23 */
  0x3de031833883e540ull,	/* add r3, rf21, 0               ; nop */
  0x3c003183788330c0ull,	/* min r3, r3, rf3               ; nop */
  0x0c00300238ede149ull,	/* add r2, rf5, r3               ; umul24 r0, r3, rf9 */
  0x3c003182fc802000ull,	/* itof r2, r2                   ; nop */
  0x3c00219638830500ull,	/* add rf22, r0, rf20            ; nop */
  0x3de031820583a027ull,	/* fadd r2, r2, 0x3f000000       ; nop */
  0x54003086bbc801c0ull,	/* nop                           ; fmul r2, r2, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbe80000ull,	/* nop                           ; mov tmut, r2 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3de031833883e541ull,	/* add r3, rf21, 1               ; nop */
  0x3c003183788330c0ull,	/* min r3, r3, rf3               ; nop */
  0x0c00300238ede149ull,	/* add r2, rf5, r3               ; umul24 r0, r3, rf9 */
  0x3c003182fc802000ull,	/* itof r2, r2                   ; nop */
  0x3c00219738830500ull,	/* add rf23, r0, rf20            ; nop */
  0x3de031820583a027ull,	/* fadd r2, r2, 0x3f000000       ; nop */
  0x54003086bbc801c0ull,	/* nop                           ; fmul r2, r2, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbe80000ull,	/* nop                           ; mov tmut, r2 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3c203186bb800000ull,	/* nop                           ; nop                         ; thrsw */
  0x3de021953883e542ull,	/* add rf21, rf21, 2             ; nop */
  0x3c003186bb800000ull,	/* nop                           ; nop */
  0x3c863186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf24 */
  0x3c867186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf25 */
  0x3c86b186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf26 */
  0x3c86f186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf27 */
  0x64003006bbf8060bull,	/* nop                           ; fmul r0, rf24.l, rf11 */
  0x74003040f5f9860cull,	/* ftoin r0, r0                  ; fmul r1, rf24.h, rf12 */
  0x64003081f5f9964dull,	/* ftoin r1, r1                  ; fmul r2, rf25.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c0031817c8313c0ull,	/* shl r1, r1, rf15              ; nop */
  0x3c003180b6808000ull,	/* or r0, r0, r1                 ; nop */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3c00318bb6830440ull,	/* or tmud, r0, rf17             ; nop */
  0x3c003346bbf80580ull,	/* nop                           ; mov tmuau, rf22 */
  0x64003006bbf8068bull,	/* nop                           ; fmul r0, rf26.l, rf11 */
  0x74003040f5f9868cull,	/* ftoin r0, r0                  ; fmul r1, rf26.h, rf12 */
  0x64003081f5f996cdull,	/* ftoin r1, r1                  ; fmul r2, rf27.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c0031817c8313c0ull,	/* shl r1, r1, rf15              ; nop */
  0x3c003180b6808000ull,	/* or r0, r0, r1                 ; nop */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3c00318bb6830440ull,	/* or tmud, r0, rf17             ; nop */
  0x3c003346bbf805c0ull,	/* nop                           ; mov tmuau, rf23 */
  0x3de031833883e540ull,	/* add r3, rf21, 0               ; nop */
  0x3c003183788330c0ull,	/* min r3, r3, rf3               ; nop */
  0x0c00300238ede149ull,	/* add r2, rf5, r3               ; umul24 r0, r3, rf9 */
  0x3c003182fc802000ull,	/* itof r2, r2                   ; nop */
  0x3c00219638830500ull,	/* add rf22, r0, rf20            ; nop */
  0x3de031820583a027ull,	/* fadd r2, r2, 0x3f000000       ; nop */
  0x54003086bbc801c0ull,	/* nop                           ; fmul r2, r2, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbe80000ull,	/* nop                           ; mov tmut, r2 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3de031833883e541ull,	/* add r3, rf21, 1               ; nop */
  0x3c003183788330c0ull,	/* min r3, r3, rf3               ; nop */
  0x0c00300238ede149ull,	/* add r2, rf5, r3               ; umul24 r0, r3, rf9 */
  0x3c003182fc802000ull,	/* itof r2, r2                   ; nop */
  0x3c00219738830500ull,	/* add rf23, r0, rf20            ; nop */
  0x3de031820583a027ull,	/* fadd r2, r2, 0x3f000000       ; nop */
  0x54003086bbc801c0ull,	/* nop                           ; fmul r2, r2, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbe80000ull,	/* nop                           ; mov tmut, r2 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3c203186bb800000ull,	/* nop                           ; nop                         ; thrsw */
  0x3de021953883e542ull,	/* add rf21, rf21, 2             ; nop */
  0x3c003186bb800000ull,	/* nop                           ; nop */
  0x3c863186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf24 */
  0x3c867186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf25 */
  0x3c86b186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf26 */
  0x3c86f186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf27 */
  0x64003006bbf8060bull,	/* nop                           ; fmul r0, rf24.l, rf11 */
  0x74003040f5f9860cull,	/* ftoin r0, r0                  ; fmul r1, rf24.h, rf12 */
  0x64003081f5f9964dull,	/* ftoin r1, r1                  ; fmul r2, rf25.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c0031817c8313c0ull,	/* shl r1, r1, rf15              ; nop */
  0x3c003180b6808000ull,	/* or r0, r0, r1                 ; nop */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3c00318bb6830440ull,	/* or tmud, r0, rf17             ; nop */
  0x3c003346bbf80580ull,	/* nop                           ; mov tmuau, rf22 */
  0x64003006bbf8068bull,	/* nop                           ; fmul r0, rf26.l, rf11 */
  0x74003040f5f9868cull,	/* ftoin r0, r0                  ; fmul r1, rf26.h, rf12 */
  0x64003081f5f996cdull,	/* ftoin r1, r1                  ; fmul r2, rf27.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c0031817c8313c0ull,	/* shl r1, r1, rf15              ; nop */
  0x3c003180b6808000ull,	/* or r0, r0, r1                 ; nop */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3c00318bb6830440ull,	/* or tmud, r0, rf17             ; nop */
  0x3c003346bbf805c0ull,	/* nop                           ; mov tmuau, rf23 */
  0x3de031833883e540ull,	/* add r3, rf21, 0               ; nop */
  0x3c003183788330c0ull,	/* min r3, r3, rf3               ; nop */
  0x0c00300238ede149ull,	/* add r2, rf5, r3               ; umul24 r0, r3, rf9 */
  0x3c003182fc802000ull,	/* itof r2, r2                   ; nop */
  0x3c00219638830500ull,	/* add rf22, r0, rf20            ; nop */
  0x3de031820583a027ull,	/* fadd r2, r2, 0x3f000000       ; nop */
  0x54003086bbc801c0ull,	/* nop                           ; fmul r2, r2, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbe80000ull,	/* nop                           ; mov tmut, r2 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3de031833883e541ull,	/* add r3, rf21, 1               ; nop */
  0x3c003183788330c0ull,	/* min r3, r3, rf3               ; nop */
  0x0c00300238ede149ull,	/* add r2, rf5, r3               ; umul24 r0, r3, rf9 */
  0x3c003182fc802000ull,	/* itof r2, r2                   ; nop */
  0x3c00219738830500ull,	/* add rf23, r0, rf20            ; nop */
  0x3de031820583a027ull,	/* fadd r2, r2, 0x3f000000       ; nop */
  0x54003086bbc801c0ull,	/* nop                           ; fmul r2, r2, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbe80000ull,	/* nop                           ; mov tmut, r2 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3c203186bb800000ull,	/* nop                           ; nop                         ; thrsw */
  0x3de021953883e542ull,	/* add rf21, rf21, 2             ; nop */
  0x3c003186bb800000ull,	/* nop                           ; nop */
  0x3c863186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf24 */
  0x3c867186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf25 */
  0x3c86b186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf26 */
  0x3c86f186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf27 */
  0x64003006bbf8060bull,	/* nop                           ; fmul r0, rf24.l, rf11 */
  0x74003040f5f9860cull,	/* ftoin r0, r0                  ; fmul r1, rf24.h, rf12 */
  0x64003081f5f9964dull,	/* ftoin r1, r1                  ; fmul r2, rf25.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c0031817c8313c0ull,	/* shl r1, r1, rf15              ; nop */
  0x3c003180b6808000ull,	/* or r0, r0, r1                 ; nop */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3c00318bb6830440ull,	/* or tmud, r0, rf17             ; nop */
  0x3c003346bbf80580ull,	/* nop                           ; mov tmuau, rf22 */
  0x64003006bbf8068bull,	/* nop                           ; fmul r0, rf26.l, rf11 */
  0x74003040f5f9868cull,	/* ftoin r0, r0                  ; fmul r1, rf26.h, rf12 */
  0x64003081f5f996cdull,	/* ftoin r1, r1                  ; fmul r2, rf27.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c0031817c8313c0ull,	/* shl r1, r1, rf15              ; nop */
  0x3c003180b6808000ull,	/* or r0, r0, r1                 ; nop */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3c00318bb6830440ull,	/* or tmud, r0, rf17             ; nop */
  0x3c003346bbf805c0ull,	/* nop                           ; mov tmuau, rf23 */
  0x3de031833883e540ull,	/* add r3, rf21, 0               ; nop */
  0x3c003183788330c0ull,	/* min r3, r3, rf3               ; nop */
  0x0c00300238ede149ull,	/* add r2, rf5, r3               ; umul24 r0, r3, rf9 */
  0x3c003182fc802000ull,	/* itof r2, r2                   ; nop */
  0x3c00219638830500ull,	/* add rf22, r0, rf20            ; nop */
  0x3de031820583a027ull,	/* fadd r2, r2, 0x3f000000       ; nop */
  0x54003086bbc801c0ull,	/* nop                           ; fmul r2, r2, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbe80000ull,	/* nop                           ; mov tmut, r2 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3de031833883e541ull,	/* add r3, rf21, 1               ; nop */
  0x3c003183788330c0ull,	/* min r3, r3, rf3               ; nop */
  0x0c00300238ede149ull,	/* add r2, rf5, r3               ; umul24 r0, r3, rf9 */
  0x3c003182fc802000ull,	/* itof r2, r2                   ; nop */
  0x3c00219738830500ull,	/* add rf23, r0, rf20            ; nop */
  0x3de031820583a027ull,	/* fadd r2, r2, 0x3f000000       ; nop */
  0x54003086bbc801c0ull,	/* nop                           ; fmul r2, r2, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbe80000ull,	/* nop                           ; mov tmut, r2 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3c203186bb800000ull,	/* nop                           ; nop                         ; thrsw */
  0x3de021953883e542ull,	/* add rf21, rf21, 2             ; nop */
  0x3c003186bb800000ull,	/* nop                           ; nop */
  0x3c863186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf24 */
  0x3c867186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf25 */
  0x3c86b186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf26 */
  0x3c86f186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf27 */
  0x64003006bbf8060bull,	/* nop                           ; fmul r0, rf24.l, rf11 */
  0x74003040f5f9860cull,	/* ftoin r0, r0                  ; fmul r1, rf24.h, rf12 */
  0x64003081f5f9964dull,	/* ftoin r1, r1                  ; fmul r2, rf25.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c0031817c8313c0ull,	/* shl r1, r1, rf15              ; nop */
  0x3c003180b6808000ull,	/* or r0, r0, r1                 ; nop */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3c00318bb6830440ull,	/* or tmud, r0, rf17             ; nop */
  0x3c003346bbf80580ull,	/* nop                           ; mov tmuau, rf22 */
  0x64003006bbf8068bull,	/* nop                           ; fmul r0, rf26.l, rf11 */
  0x74003040f5f9868cull,	/* ftoin r0, r0                  ; fmul r1, rf26.h, rf12 */
  0x64003081f5f996cdull,	/* ftoin r1, r1                  ; fmul r2, rf27.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c0031817c8313c0ull,	/* shl r1, r1, rf15              ; nop */
  0x3c003180b6808000ull,	/* or r0, r0, r1                 ; nop */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3c00318bb6830440ull,	/* or tmud, r0, rf17             ; nop */
  0x3c003346bbf805c0ull,	/* nop                           ; mov tmuau, rf23 */
  0x3de031833883e540ull,	/* add r3, rf21, 0               ; nop */
  0x3c003183788330c0ull,	/* min r3, r3, rf3               ; nop */
  0x0c00300238ede149ull,	/* add r2, rf5, r3               ; umul24 r0, r3, rf9 */
  0x3c003182fc802000ull,	/* itof r2, r2                   ; nop */
  0x3c00219638830500ull,	/* add rf22, r0, rf20            ; nop */
  0x3de031820583a027ull,	/* fadd r2, r2, 0x3f000000       ; nop */
  0x54003086bbc801c0ull,	/* nop                           ; fmul r2, r2, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbe80000ull,	/* nop                           ; mov tmut, r2 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3de031833883e541ull,	/* add r3, rf21, 1               ; nop */
  0x3c003183788330c0ull,	/* min r3, r3, rf3               ; nop */
  0x0c00300238ede149ull,	/* add r2, rf5, r3               ; umul24 r0, r3, rf9 */
  0x3c003182fc802000ull,	/* itof r2, r2                   ; nop */
  0x3c00219738830500ull,	/* add rf23, r0, rf20            ; nop */
  0x3de031820583a027ull,	/* fadd r2, r2, 0x3f000000       ; nop */
  0x54003086bbc801c0ull,	/* nop                           ; fmul r2, r2, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbe80000ull,	/* nop                           ; mov tmut, r2 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3c203186bb800000ull,	/* nop                           ; nop                         ; thrsw */
  0x3de021953883e542ull,	/* add rf21, rf21, 2             ; nop */
  0x3c003186bb800000ull,	/* nop                           ; nop */
  0x3c863186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf24 */
  0x3c867186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf25 */
  0x3c86b186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf26 */
  0x3c86f186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf27 */
  0x64003006bbf8060bull,	/* nop                           ; fmul r0, rf24.l, rf11 */
  0x74003040f5f9860cull,	/* ftoin r0, r0                  ; fmul r1, rf24.h, rf12 */
  0x64003081f5f9964dull,	/* ftoin r1, r1                  ; fmul r2, rf25.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c0031817c8313c0ull,	/* shl r1, r1, rf15              ; nop */
  0x3c003180b6808000ull,	/* or r0, r0, r1                 ; nop */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3c00318bb6830440ull,	/* or tmud, r0, rf17             ; nop */
  0x3c003346bbf80580ull,	/* nop                           ; mov tmuau, rf22 */
  0x64003006bbf8068bull,	/* nop                           ; fmul r0, rf26.l, rf11 */
  0x74003040f5f9868cull,	/* ftoin r0, r0                  ; fmul r1, rf26.h, rf12 */
  0x64003081f5f996cdull,	/* ftoin r1, r1                  ; fmul r2, rf27.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c0031817c8313c0ull,	/* shl r1, r1, rf15              ; nop */
  0x3c003180b6808000ull,	/* or r0, r0, r1                 ; nop */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3c00318bb6830440ull,	/* or tmud, r0, rf17             ; nop */
  0x3c003346bbf805c0ull,	/* nop                           ; mov tmuau, rf23 */
  0x3de031833883e540ull,	/* add r3, rf21, 0               ; nop */
  0x3c003183788330c0ull,	/* min r3, r3, rf3               ; nop */
  0x0c00300238ede149ull,	/* add r2, rf5, r3               ; umul24 r0, r3, rf9 */
  0x3c003182fc802000ull,	/* itof r2, r2                   ; nop */
  0x3c00219638830500ull,	/* add rf22, r0, rf20            ; nop */
  0x3de031820583a027ull,	/* fadd r2, r2, 0x3f000000       ; nop */
  0x54003086bbc801c0ull,	/* nop                           ; fmul r2, r2, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbe80000ull,	/* nop                           ; mov tmut, r2 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3de031833883e541ull,	/* add r3, rf21, 1               ; nop */
  0x3c003183788330c0ull,	/* min r3, r3, rf3               ; nop */
  0x0c00300238ede149ull,	/* add r2, rf5, r3               ; umul24 r0, r3, rf9 */
  0x3c003182fc802000ull,	/* itof r2, r2                   ; nop */
  0x3c00219738830500ull,	/* add rf23, r0, rf20            ; nop */
  0x3de031820583a027ull,	/* fadd r2, r2, 0x3f000000       ; nop */
  0x54003086bbc801c0ull,	/* nop                           ; fmul r2, r2, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbe80000ull,	/* nop                           ; mov tmut, r2 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3c203186bb800000ull,	/* nop                           ; nop                         ; thrsw */
  0x3de021953883e542ull,	/* add rf21, rf21, 2             ; nop */
  0x3c003186bb800000ull,	/* nop                           ; nop */
  0x3c863186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf24 */
  0x3c867186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf25 */
  0x3c86b186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf26 */
  0x3c86f186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf27 */
  0x64003006bbf8060bull,	/* nop                           ; fmul r0, rf24.l, rf11 */
  0x74003040f5f9860cull,	/* ftoin r0, r0                  ; fmul r1, rf24.h, rf12 */
  0x64003081f5f9964dull,	/* ftoin r1, r1                  ; fmul r2, rf25.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c0031817c8313c0ull,	/* shl r1, r1, rf15              ; nop */
  0x3c003180b6808000ull,	/* or r0, r0, r1                 ; nop */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3c00318bb6830440ull,	/* or tmud, r0, rf17             ; nop */
  0x3c003346bbf80580ull,	/* nop                           ; mov tmuau, rf22 */
  0x64003006bbf8068bull,	/* nop                           ; fmul r0, rf26.l, rf11 */
  0x74003040f5f9868cull,	/* ftoin r0, r0                  ; fmul r1, rf26.h, rf12 */
  0x64003081f5f996cdull,	/* ftoin r1, r1                  ; fmul r2, rf27.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c0031817c8313c0ull,	/* shl r1, r1, rf15              ; nop */
  0x3c003180b6808000ull,	/* or r0, r0, r1                 ; nop */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3c00318bb6830440ull,	/* or tmud, r0, rf17             ; nop */
  0x3c003346bbf805c0ull,	/* nop                           ; mov tmuau, rf23 */
  0x3de031833883e540ull,	/* add r3, rf21, 0               ; nop */
  0x3c003183788330c0ull,	/* min r3, r3, rf3               ; nop */
  0x0c00300238ede149ull,	/* add r2, rf5, r3               ; umul24 r0, r3, rf9 */
  0x3c003182fc802000ull,	/* itof r2, r2                   ; nop */
  0x3c00219638830500ull,	/* add rf22, r0, rf20            ; nop */
  0x3de031820583a027ull,	/* fadd r2, r2, 0x3f000000       ; nop */
  0x54003086bbc801c0ull,	/* nop                           ; fmul r2, r2, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbe80000ull,	/* nop                           ; mov tmut, r2 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3de031833883e541ull,	/* add r3, rf21, 1               ; nop */
  0x3c003183788330c0ull,	/* min r3, r3, rf3               ; nop */
  0x0c00300238ede149ull,	/* add r2, rf5, r3               ; umul24 r0, r3, rf9 */
  0x3c003182fc802000ull,	/* itof r2, r2                   ; nop */
  0x3c00219738830500ull,	/* add rf23, r0, rf20            ; nop */
  0x3de031820583a027ull,	/* fadd r2, r2, 0x3f000000       ; nop */
  0x54003086bbc801c0ull,	/* nop                           ; fmul r2, r2, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbe80000ull,	/* nop                           ; mov tmut, r2 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3c203186bb800000ull,	/* nop                           ; nop                         ; thrsw */
  0x3de021953883e542ull,	/* add rf21, rf21, 2             ; nop */
  0x3c003186bb800000ull,	/* nop                           ; nop */
  0x3c863186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf24 */
  0x3c867186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf25 */
  0x3c86b186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf26 */
  0x3c86f186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf27 */
  0x64003006bbf8060bull,	/* nop                           ; fmul r0, rf24.l, rf11 */
  0x74003040f5f9860cull,	/* ftoin r0, r0                  ; fmul r1, rf24.h, rf12 */
  0x64003081f5f9964dull,	/* ftoin r1, r1                  ; fmul r2, rf25.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c0031817c8313c0ull,	/* shl r1, r1, rf15              ; nop */
  0x3c003180b6808000ull,	/* or r0, r0, r1                 ; nop */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3c00318bb6830440ull,	/* or tmud, r0, rf17             ; nop */
  0x3c003346bbf80580ull,	/* nop                           ; mov tmuau, rf22 */
  0x64003006bbf8068bull,	/* nop                           ; fmul r0, rf26.l, rf11 */
  0x74003040f5f9868cull,	/* ftoin r0, r0                  ; fmul r1, rf26.h, rf12 */
  0x64003081f5f996cdull,	/* ftoin r1, r1                  ; fmul r2, rf27.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c0031817c8313c0ull,	/* shl r1, r1, rf15              ; nop */
  0x3c003180b6808000ull,	/* or r0, r0, r1                 ; nop */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3c00318bb6830440ull,	/* or tmud, r0, rf17             ; nop */
  0x3c003346bbf805c0ull,	/* nop                           ; mov tmuau, rf23 */
  0x3de031833883e540ull,	/* add r3, rf21, 0               ; nop */
  0x3c003183788330c0ull,	/* min r3, r3, rf3               ; nop */
  0x0c00300238ede149ull,	/* add r2, rf5, r3               ; umul24 r0, r3, rf9 */
  0x3c003182fc802000ull,	/* itof r2, r2                   ; nop */
  0x3c00219638830500ull,	/* add rf22, r0, rf20            ; nop */
  0x3de031820583a027ull,	/* fadd r2, r2, 0x3f000000       ; nop */
  0x54003086bbc801c0ull,	/* nop                           ; fmul r2, r2, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbe80000ull,	/* nop                           ; mov tmut, r2 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3de031833883e541ull,	/* add r3, rf21, 1               ; nop */
  0x3c003183788330c0ull,	/* min r3, r3, rf3               ; nop */
  0x0c00300238ede149ull,	/* add r2, rf5, r3               ; umul24 r0, r3, rf9 */
  0x3c003182fc802000ull,	/* itof r2, r2                   ; nop */
  0x3c00219738830500ull,	/* add rf23, r0, rf20            ; nop */
  0x3de031820583a027ull,	/* fadd r2, r2, 0x3f000000       ; nop */
  0x54003086bbc801c0ull,	/* nop                           ; fmul r2, r2, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbe80000ull,	/* nop                           ; mov tmut, r2 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3c203186bb800000ull,	/* nop                           ; nop                         ; thrsw */
  0x3de021953883e542ull,	/* add rf21, rf21, 2             ; nop */
  0x3c003186bb800000ull,	/* nop                           ; nop */
  0x3c863186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf24 */
  0x3c867186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf25 */
  0x3c86b186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf26 */
  0x3c86f186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf27 */
  0x64003006bbf8060bull,	/* nop                           ; fmul r0, rf24.l, rf11 */
  0x74003040f5f9860cull,	/* ftoin r0, r0                  ; fmul r1, rf24.h, rf12 */
  0x64003081f5f9964dull,	/* ftoin r1, r1                  ; fmul r2, rf25.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c0031817c8313c0ull,	/* shl r1, r1, rf15              ; nop */
  0x3c003180b6808000ull,	/* or r0, r0, r1                 ; nop */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3c00318bb6830440ull,	/* or tmud, r0, rf17             ; nop */
  0x3c003346bbf80580ull,	/* nop                           ; mov tmuau, rf22 */
  0x64003006bbf8068bull,	/* nop                           ; fmul r0, rf26.l, rf11 */
  0x74003040f5f9868cull,	/* ftoin r0, r0                  ; fmul r1, rf26.h, rf12 */
  0x64003081f5f996cdull,	/* ftoin r1, r1                  ; fmul r2, rf27.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c0031817c8313c0ull,	/* shl r1, r1, rf15              ; nop */
  0x3c003180b6808000ull,	/* or r0, r0, r1                 ; nop */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3c00318bb6830440ull,	/* or tmud, r0, rf17             ; nop */
  0x3c003346bbf805c0ull,	/* nop                           ; mov tmuau, rf23 */
  0x3de031833883e540ull,	/* add r3, rf21, 0               ; nop */
  0x3c003183788330c0ull,	/* min r3, r3, rf3               ; nop */
  0x0c00300238ede149ull,	/* add r2, rf5, r3               ; umul24 r0, r3, rf9 */
  0x3c003182fc802000ull,	/* itof r2, r2                   ; nop */
  0x3c00219638830500ull,	/* add rf22, r0, rf20            ; nop */
  0x3de031820583a027ull,	/* fadd r2, r2, 0x3f000000       ; nop */
  0x54003086bbc801c0ull,	/* nop                           ; fmul r2, r2, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbe80000ull,	/* nop                           ; mov tmut, r2 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3de031833883e541ull,	/* add r3, rf21, 1               ; nop */
  0x3c003183788330c0ull,	/* min r3, r3, rf3               ; nop */
  0x0c00300238ede149ull,	/* add r2, rf5, r3               ; umul24 r0, r3, rf9 */
  0x3c003182fc802000ull,	/* itof r2, r2                   ; nop */
  0x3c00219738830500ull,	/* add rf23, r0, rf20            ; nop */
  0x3de031820583a027ull,	/* fadd r2, r2, 0x3f000000       ; nop */
  0x54003086bbc801c0ull,	/* nop                           ; fmul r2, r2, rf7 */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3e403186bb800000ull,	/* nop                           ; nop                         ; wrtmuc */
  0x3c003886bbe80000ull,	/* nop                           ; mov tmut, r2 */
  0x3c003846bbf804c0ull,	/* nop                           ; mov tmus, rf19 */
  0x3c203186bb800000ull,	/* nop                           ; nop                         ; thrsw */
  0x3c203186bb800000ull,	/* nop                           ; nop                         ; thrsw */
  0x3de021953883e542ull,	/* add rf21, rf21, 2             ; nop */
  0x3c863186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf24 */
  0x3c867186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf25 */
  0x3c86b186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf26 */
  0x3c86f186bb800000ull,	/* nop                           ; nop                         ; ldtmu.rf27 */
  0x64003006bbf8060bull,	/* nop                           ; fmul r0, rf24.l, rf11 */
  0x74003040f5f9860cull,	/* ftoin r0, r0                  ; fmul r1, rf24.h, rf12 */
  0x64003081f5f9964dull,	/* ftoin r1, r1                  ; fmul r2, rf25.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c0031817c8313c0ull,	/* shl r1, r1, rf15              ; nop */
  0x3c003180b6808000ull,	/* or r0, r0, r1                 ; nop */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3c00318bb6830440ull,	/* or tmud, r0, rf17             ; nop */
  0x3c003346bbf80580ull,	/* nop                           ; mov tmuau, rf22 */
  0x64003006bbf8068bull,	/* nop                           ; fmul r0, rf26.l, rf11 */
  0x74003040f5f9868cull,	/* ftoin r0, r0                  ; fmul r1, rf26.h, rf12 */
  0x64003081f5f996cdull,	/* ftoin r1, r1                  ; fmul r2, rf27.l, rf13 */
  0x3c0031807c830380ull,	/* shl r0, r0, rf14              ; nop */
  0x3c003182f581a000ull,	/* ftoin r2, r2                  ; nop */
  0x3c0031817c8313c0ull,	/* shl r1, r1, rf15              ; nop */
  0x3c003180b6808000ull,	/* or r0, r0, r1                 ; nop */
  0x3c0031827c832400ull,	/* shl r2, r2, rf16              ; nop */
  0x3c003180b6810000ull,	/* or r0, r0, r2                 ; nop */
  0x3c00318bb6830440ull,	/* or tmud, r0, rf17             ; nop */
  0x3c003346bbf805c0ull,	/* nop                           ; mov tmuau, rf23 */
  0x3c003186bb815000ull,	/* tmuwt -                       ; nop */
  0x3c203186bb800000ull,	/* nop                           ; nop                         ; thrsw */
  0x3c003186bb800000ull,	/* nop                           ; nop */
  0x3c003186bb800000ull,	/* nop                           ; nop */
};
