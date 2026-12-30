/***************************************************************************
 *   RANDOM.C                                                              *
 *                                                                         *
 *   Random numbers.  A table of 55 longs is walked round; it is filled    *
 *   from the time of day the first time a number is asked for.            *
 ***************************************************************************/

#include "HOST.H"
#include "SFALIB.H"

static int rndready = 0;        /* 1 = the table is filled            */
static int rndpos = 0;          /* next entry of the table            */
static unsigned long rndtab[55];  /* the table                          */

/*
Returns a random number from lo to hi inclusive.
*/
int rndint(          /* random number in [lo, hi]            */
             int lo, /*   lowest value                       */
             int hi) /*   highest value                      */
{
  return ((int)rndlong((long)lo, (long)hi));
}

/*
Returns a random long from lo to hi inclusive.
*/
long rndlong(         /* random long in [lo, hi]              */
             long lo, /*   lowest value                       */
             long hi) /*   highest value                      */
{
  return (rndnext(hi - lo) + lo);
}

/*
Makes the next number, from 0 to limit inclusive.  A negative limit fills
the table again first (regcheck() does so at start-up).
*/
long rndnext(            /* next random number                   */
             long limit) /*   highest value                      */
{
  int i;
  unsigned long value;

  if (!rndready || limit < 0) {
    rndready = 1;
    rndtab[0] = (0x659F1BB3L ^ now()) + 1;
    for (i = 1; i < 55; ++i) {
      rndtab[i] = (rotr32(rndtab[i - 1], 1) ^ rndtab[0]) + 1;
    }
    limit = limit < 0 ? -limit : limit;
  }
  value = (rndtab[rndpos] ^ rotr32(rndtab[(rndpos + 29) % 55], 1)) + 1;
  rndtab[rndpos] = value;
  rndpos = (rndpos + 1) % 55;
  return (value % (limit + 1));
}
