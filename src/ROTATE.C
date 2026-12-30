/***************************************************************************
 *   ROTATE.C                                                              *
 *                                                                         *
 *   Rotates values of 32, 16 and 8 bits, one place at a time.             *
 ***************************************************************************/

#include "HOST.H"
#include "SFALIB.H"

#define TOPBIT (~(~0U >> 1)) /* the highest bit of an int */

/*
Rotates a 32-bit value right by count places.
*/
unsigned long rotr32(                     /* rotate 32 bits right      */
                     unsigned long value, /*   value                   */
                     INT16 count)         /*   places                  */
{
  int i, bit;

  for (i = 0; i < count; i++) {
    /* the bit that drops off comes back at the top */
    bit = (int)(value & 1);
    value >>= 1;
    if (bit) {
      value |= 0x80000000L;
    }
  }
  return (value);
}

/*
Rotates a 32-bit value left by count places.
*/
unsigned long rotl32(                     /* rotate 32 bits left       */
                     unsigned long value, /*   value                   */
                     INT16 count)         /*   places                  */
{
  int i, bit;

  for (i = 0; i < count; i++) {
    /* the bit that drops off comes back at the bottom */
    bit = (value & 0x80000000L) ? 1 : 0;
    value <<= 1;
    if (bit) {
      value |= 1;
    }
  }
  return (value);
}

/*
The 16-bit version of rotr32().  (sic) The top bit is set with the 32-bit
constant, so it is lost: the routine only shifts.
*/
UINT16 rotr16(                /* rotate 16 bits right                */
                UINT16 value, /*   value                             */
                INT16 count)    /*   places                            */
{
  int i, bit;

  for (i = 0; i < count; i++) {
    bit = value & 1;
    value >>= 1;
    if (bit) {
      value |= TOPBIT;
    }
  }
  return (value);
}

/*
The 16-bit version of rotl32().  (sic) The test uses the 32-bit constant,
so it is never true: the routine only shifts.
*/
UINT16 rotl16(                /* rotate 16 bits left                 */
                UINT16 value, /*   value                             */
                INT16 count)    /*   places                            */
{
  int i, bit;

  for (i = 0; i < count; i++) {
    bit = (value & TOPBIT) ? 1 : 0;
    value <<= 1;
    if (bit) {
      value |= 1;
    }
  }
  return (value);
}

/*
The 8-bit version of rotr32(), with the same mistake as rotr16().
*/
unsigned char rotr8(                     /* rotate 8 bits right        */
                    unsigned char value, /*   value                    */
                    INT16 count)         /*   places                   */
{
  int i, bit;

  for (i = 0; i < count; i++) {
    bit = value & 1;
    value >>= 1;
    if (bit) {
      value |= TOPBIT;
    }
  }
  return (value);
}

/*
The 8-bit version of rotl32(), with the same mistake as rotl16().
*/
unsigned char rotl8(                     /* rotate 8 bits left         */
                    unsigned char value, /*   value                    */
                    INT16 count)         /*   places                   */
{
  int i, bit;

  for (i = 0; i < count; i++) {
    bit = (value & (unsigned char)TOPBIT) ? 1 : 0;
    value <<= 1;
    if (bit) {
      value |= 1;
    }
  }
  return (value);
}
