/* Names that nothing uses. The compiler numbers every name as it is declared and orders operands
 * and registers by those numbers, in cycles of 32, 64 and 512; so what a function compiles to depends
 * on how many names came before it. The headers of the original declared more than ours do. The
 * number here was found by trying: with it, all of day.c that depends on it matches. */
#ifndef NAMES_H
#define NAMES_H

extern int n000, n001, n002, n003, n004, n005, n006, n007, n008, n009, n010, n011, n012, n013, n014, n015;
extern int n016, n017, n018, n019, n020, n021, n022, n023, n024, n025, n026, n027, n028, n029, n030, n031;
extern int n032, n033, n034, n035, n036, n037, n038, n039, n040, n041, n042, n043, n044, n045, n046, n047;
extern int n048, n049, n050, n051, n052, n053, n054, n055, n056, n057, n058, n059, n060, n061, n062, n063;
extern int n064, n065, n066, n067, n068, n069, n070, n071, n072, n073, n074, n075, n076, n077, n078, n079;
extern int n080, n081, n082, n083, n084, n085, n086, n087, n088, n089, n090, n091, n092, n093, n094, n095;
extern int n096, n097, n098, n099, n100, n101, n102, n103, n104, n105, n106, n107, n108, n109, n110, n111;
extern int n112, n113, n114, n115, n116, n117, n118, n119, n120, n121, n122, n123, n124, n125, n126, n127;
extern int n128, n129, n130, n131, n132, n133, n134, n135, n136, n137, n138, n139, n140, n141, n142, n143;
extern int n144, n145, n146, n147, n148, n149, n150, n151, n152, n153, n154, n155, n156, n157, n158, n159;
extern int n160, n161, n162, n163, n164, n165, n166, n167, n168, n169, n170, n171, n172, n173, n174, n175;
extern int n176, n177, n178, n179, n180, n181, n182, n183, n184, n185, n186, n187, n188, n189, n190, n191;
extern int n192, n193, n194, n195, n196, n197, n198, n199, n200, n201, n202, n203, n204, n205, n206, n207;
extern int n208, n209, n210, n211, n212, n213, n214, n215, n216, n217, n218, n219, n220, n221, n222, n223;

#endif
