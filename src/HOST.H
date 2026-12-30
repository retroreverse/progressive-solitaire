/***************************************************************************
 *   HOST.H                                                                *
 *                                                                         *
 *   The host's interface.  The sources use the names of the Worldgroup 3  *
 *   SDK.  GCWINNT is defined for Worldgroup NT, GCDOS for Worldgroup 3    *
 *   DOS, MBBS6 for The Major BBS 6.25; without them it is Worldgroup 1/2. *
 ***************************************************************************/
#ifndef HOST_H
#define HOST_H

#ifdef GCWINNT                     /* the SDK this module was made with had  */
#define addcrd addcrd_gbool        /*   an INT for addcrd()'s last argument, */
#endif                             /*   as in Worldgroup 3.00; ours a GBOOL  */
#include "gcomm.h"
#include "majorbbs.h"
#ifdef GCWINNT
#undef addcrd
extern INT addcrd(CHAR *keyuid,const CHAR *tckstg,INT real);
#endif
#ifndef MBBS6
#include "gcspsrv.h"
#endif

/* 16 bits everywhere: an int in DOS, a short in NT                          */
#ifdef GCWINNT
typedef short INT16;
typedef unsigned short UINT16;
#else
typedef int INT16;
typedef unsigned UINT16;
#endif

#ifdef GCWINNT

#define HOSTNAME "WG3NT"           /* part of the text a key is made from    */

#elif defined(GCDOS)

#define HOSTNAME "WG3D"            /* part of the text a key is made from    */

#else

#ifdef MBBS6
#define HOSTNAME "MBBS"
#else
#define HOSTNAME "WG12"
#endif

typedef int GBOOL;
typedef FILE *HMCVFILE;            /* an open message file                   */
typedef BTVFILE DFAFILE;

#define dfaOpen(name,length,owner)   opnbtv(name,length)
#define dfaClose(file)               clsbtv(file)
#define dfaSetBlk(file)              setbtv(file)
#define dfaRstBlk()                  rstbtv()
#define dfaAcqEQ(record,key,keynum)  acqbtv(record,key,keynum)
#define dfaAcqGT(record,key,keynum)  agtbtv(record,key,keynum)
#define dfaAcqLO(record,keynum)      alobtv(record,keynum)
#define dfaAcqHI(record,keynum)      ahibtv(record,keynum)
#define dfaAbsRec(record,keynum)     gcrbtv(record,keynum)
#define dfaGetEQ(record,key,keynum)  geqbtv(record,key,keynum)
#define dfaQueryEQ(key,keynum)       qeqbtv(key,keynum)
#define dfaQueryPR()                 qprbtv()
#define dfaInsert(record)            insbtv(record)
#define dfaUpdate(record)            updbtv(record)
#define dfaDelete()                  delbtv()

/* a data packet has no field descriptions yet */
#define rsp2read(name,length,value,fields)   rsp2read(name,length,value)
#define rsp2write(ok,length,value,fields)    rsp2write(ok,length,value)
#define senddpk(chan,app,priority,name,length,value,fields) \
        senddpk(chan,app,priority,name,length,value)

#define usroff(chan)                 (&user[chan])
#define usrcls                       class

#endif

#endif
