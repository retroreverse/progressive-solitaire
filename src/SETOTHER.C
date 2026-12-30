/***************************************************************************
 *   SETOTHER.C                                                            *
 *                                                                         *
 *   Points the host's othusn, othusp and othuap at a channel.             *
 ***************************************************************************/

#include "HOST.H"
#include "SFALIB.H"

void
set_other(
int chan)
{
     othusn=chan;
     othusp=usroff(othusn);
#if !defined(GCWINNT) && !defined(GCDOS)
     othexp=extoff(othusn);
#endif
     othuap=uacoff(othusn);
}
