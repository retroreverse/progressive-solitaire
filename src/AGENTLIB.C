/***************************************************************************
 *   AGENTLIB.C                                                            *
 *                                                                         *
 *   The routines of a client/server agent.  The module's client_read()    *
 *   and client_write() write the answer to prfbuf, or set rspptr and      *
 *   rsplen; these send it.                                                *
 ***************************************************************************/

#include "HOST.H"
#include "AGENTLIB.H"

INT16 rsplen;
char *rspptr;
#ifdef GCWINNT
struct flddef *rspfda;
#define FIELDS rspfda
#else
#define FIELDS NULL
#endif

void
agent_read(                        /* the client reads a dynapak             */
int direction,
struct saunam *dpknam)
{
     if (client_read(direction,dpknam)) {
          finish_response();
          rsp2read(dpknam,rsplen,rspptr,FIELDS);
     }
     else {
          rejectreq();
     }
     clrprf();
}

void
agent_write(                       /* the client writes a dynapak            */
struct saunam *dpknam,
UINT16 length,
void *value)
{
     if (client_write(dpknam,length,value)) {
          finish_response();
          rsp2write(1,rsplen,rspptr,FIELDS);
     }
     else {
          rejectreq();
     }
     clrprf();
}

void
agent_done(void)                   /* a transfer is done                     */
{
}

/* The name is the original's: except in the Worldgroup 3 DOS build the agent table got
   the abort() of the start-up object or of the C library instead of this one. */
void
abort(void)                        /* a transfer was broken off              */
{
}

void
finish_response(void)              /* clean an answer that is in prfbuf      */
{
     if (rspptr == prfbuf) {
          if (*prfbuf == ' ') {
               movmem(prfbuf+1,prfbuf,strlen(prfbuf));
               clean_text(prfbuf);
          }
          else {
               clean_text(prfbuf+1);
          }
     }
}

void
hold_response(void)                /* move the answer from prfbuf to rsptmp  */
{
     INT16 n;

     n=strlen(prfbuf);
     movmem(prfbuf,rsptmp,n+1);
     rspptr=rsptmp;
     rsplen=n;
}

void
clean_text(                        /* make text fit for a client             */
char *text)
{
     stpans(text);
     skip_to_letter(text);
     join_lines(text);
}

void
skip_to_letter(                    /* drop what comes before the first letter*/
char *text)
{
     char *p;

     for (p=text ; *p != '\0' && !isalpha(*p) ; p++) {
     }
     movmem(p,text,strlen(p)+1);
}

void
join_lines(                        /* a line feed becomes a space, or a      */
char *text)                        /*   return after a return                */
{
     INT16 before=-1;
     char *p;

     for (p=text ; *p != '\0' ; p++) {
          switch (*p) {
          case '\n':
               if (before == '\r') {
                    *p='\r';
               }
               else {
                    *p=' ';
               }
               break;
          }
          before=*p;
     }
}
