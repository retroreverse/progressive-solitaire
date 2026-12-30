/***************************************************************************
 *   SFALIB.H                                                              *
 *                                                                         *
 *   The Soft Arts library: registration, other users, random numbers,     *
 *   client programs and formatted text.  Include it after HOST.H.         *
 ***************************************************************************/
#ifndef SFALIB_H
#define SFALIB_H

#include <stdarg.h>

struct digest {                    /* SHA.C: a digest being made             */
     unsigned long h[5];           /* +00  running hash                      */
     unsigned long count[2];       /* +14  length in bits, low half first    */
     unsigned long block[16];      /* +1C  the block being filled            */
};

/* the module's own: every module of this vendor defines these */
extern char *hostname;             /* the host it is made for                */
extern char mdfname[];             /* its .MDF file                          */

/* REGCHECK.C, REGLABEL.C, PRODUCT.C: registration */
#ifndef REGCHECK_C                 /* (that file defines them)               */
extern char *vertxt;               /* version, "1.03"                        */
extern int regdemo;                /* 1 = no valid registration key          */
extern int regedition;             /* most users at a time, 0 = no limit     */
#endif
extern HMCVFILE regcheck(char *name,int *messages,int lookup);
extern char *regkey(unsigned long value);
extern int find_key_edition(char *name,char *entered);
extern void set_edition(int *edition,int clear);
extern void regguard(void);
extern char *reglabel(void);
extern long version_number(void);
extern void show_product_line(char *name);

/* SPR2.C, VSPR2.C, UPTEXT.C: text */
extern char *spr2(char *fmt,...);
extern char *vspr2(char *fmt,va_list args);
extern char *upper_text(char *s);

/* ISONLINE.C, SETOTHER.C, FINDUSER.C: other users */
extern int is_online(int chan,int hidden);
extern void set_other(int chan);
extern int find_user(char *userid);

/* RANDOM.C: random numbers */
extern int rndint(int low,int high);
extern long rndlong(long low,long high);
extern long rndnext(long limit);

/* ROTATE.C: rotate the bits of a number */
extern unsigned long rotr32(unsigned long value,INT16 count);
extern unsigned long rotl32(unsigned long value,INT16 count);
extern UINT16 rotr16(UINT16 value,INT16 count);
extern UINT16 rotl16(UINT16 value,INT16 count);
extern unsigned char rotr8(unsigned char value,INT16 count);
extern unsigned char rotl8(unsigned char value,INT16 count);

/* SHA.C: the digest that a registration key is made of */
extern unsigned long sha_first_word(INT16 length,char *text);
extern void sha_init(struct digest *d);
extern void sha_update(struct digest *d,INT16 length,char *text);
extern void sha_transform(struct digest *d);
extern void sha_final(struct digest *d);
extern void sha_swap_words(unsigned long *data,INT16 length);

#endif
