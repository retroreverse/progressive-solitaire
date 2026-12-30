/***************************************************************************
 *   AGENTLIB.H                                                            *
 *                                                                         *
 *   The part of the Soft Arts library for client/server agents.           *
 ***************************************************************************/
#ifndef AGENTLIB_H
#define AGENTLIB_H

extern INT16 rsplen;               /* length of the answer, -1 = a text      */
extern char *rspptr;               /* the answer                             */
#ifdef GCWINNT
extern struct flddef *rspfda;      /* its field descriptions, NULL = none    */
#endif

extern void agent_read(int direction,struct saunam *dpknam);
extern void agent_write(struct saunam *dpknam,UINT16 length,void *value);
extern void agent_done(void);
extern void abort(void);
extern void finish_response(void);
extern void hold_response(void);
extern void clean_text(char *text);
extern void skip_to_letter(char *text);
extern void join_lines(char *text);

/* the module's own: what agent_read() and agent_write() call */
extern GBOOL client_read(INT16 direction,struct saunam *dpknam);
extern GBOOL client_write(struct saunam *dpknam,UINT16 length,void *value);

#endif
