/***************************************************************************
 *   SOLAGENT.C                                                            *
 *                                                                         *
 *   Progressive Klondike Solitaire (Soft Arts Ltd.): the agent for the    *
 *   client program SFASO102.EXE.  The client reads and writes dynapaks    *
 *   named "sau:..."; the answers are fields with tabs between them.       *
 ***************************************************************************/

#include "HOST.H"
#include "SFALIB.H"
#include "AGENTLIB.H"
#include "SFASOL.H"

/* bits of the answer to "sau:keys" */
#define MAYSYSOP 1                 /* is a Sysop                             */
#define MAYPLAY  2                 /* has the key to play                    */
#define MAYAGENT 4                 /* has the key for the client             */

/* answers to "sau:Newgame" */
#define NEWOK     1
#define NEWCREDS  (-3)             /* has not the credits for the jackpot    */
#define NEWPAY    (-4)             /*   and there are no free games          */

void begin_request(void);
int may_play(void);
void send_access(void);
int new_game(char *name);
void quit_client(char *name);
void send_saved(void);
void send_deal(void);
int client_move(char *name);
void send_topten(void);
void notify(char *event);
int client_card(INT16 card);
void send_report(void);

struct agent solagent={
     "SFASOL",agent_read,agent_write,agent_done,abort
};
INT16 rights;                      /* the answer to "sau:keys"               */
char *agtkey;                      /* AGTKEY: key needed for the client      */

void
init_agent(void)                   /* start-up of the agent                  */
{
     register_agent(&solagent);
     agtkey=stgopt(AGTKEY);
}

void
begin_request(void)                /* get ready to answer a request          */
{
     prf(" ");
     setmbk(solmb);
     ses=get_session(usrnum);
     rspptr=prfbuf;
     rsplen=-1;
#ifdef GCWINNT
     rspfda=NULL;
#endif
}

int                                /*   0 = no, the reason is in prfbuf      */
may_play(void)                     /* may this user play                     */
{
     if (!hasmkey(SOLITKEY)) {
          prf("%d",-1);
          return(0);
     }
     if (regedition > 0 && count_players() >= regedition) {
          prf("%d",-2);
          return(0);
     }
     return(1);
}

void
send_access(void)                  /* what may this user do                  */
{
     rights=0;
     if (HAS_MASTER()) {
          rights|=MAYSYSOP;
     }
     if (hasmkey(SOLITKEY)) {
          rights|=MAYPLAY;
     }
     if (haskey(agtkey)) {
          rights|=MAYAGENT;
     }
     rspptr=(char *)&rights;
     rsplen=sizeof(rights);
}

GBOOL                              /*   0 = reject the request               */
client_read(                       /* the client reads a dynapak             */
INT16 direction,
struct saunam *dpknam)
{
     char *name;
     int n;

     if (stdchk(agtkey)) {
          begin_request();
          if (regdemo && ses->moves >= DEMOLIM) {
               notify("Demo");
               setmem(ses,sizeof(struct player),0);
               return(1);
          }
          name=cnvs2d(dpknam);
          dfaSetBlk(soldat);
          if (sameas("sau:keys",name)) {
               send_access();
               return(1);
          }
          if (sameas("sau:Settings",name)) {
               n=find_player(1);
               if (ses->cardback < 0 || ses->cardback > LASTBACK) {
                    ses->cardback=DEFBACK;
               }
               prf("%s\t%s\t%s\t%d\t%d\t%d\t%d\t",l2as(ses->faceclr),
                   l2as(ses->textclr),l2as(ses->tableclr),ses->cardback,
                   ses->flags&CLIOPT ? 1 : 0,n,
                   HAS_MASTER() ? 0 : haskey(kforce));
               hold_response();
               return(1);
          }
          if (sameas("sau:Saved",name)) {
               if (may_play()) {
                    prf("%d\t",ses->flags&SAVED ? 1 : 0);
                    prf("%d\t%d\t%s\t%s\t%s\t%s\t",doprog,koption,
                        l2as(progchge),l2as(jackpot),l2as(ses->wins),
                        l2as(ses->losses));
                    if (ses->flags&SAVED) {
                         prf("%d\t",ses->flags&FORPOT ? 1 : 0);
                         send_saved();
                         ses->flags|=DEALT;
                    }
                    ses->flags|=PLAYING;
               }
               hold_response();
               return(1);
          }
          if (sameas("sau:Topten",name)) {
               send_topten();
               return(1);
          }
          if (sameto("sau:Newgame",name)) {
               find_player(1);
               if (!(ses->flags&SAVED) && !(ses->flags&DEALT)) {
                    new_game(name);
                    hold_response();
               }
               return(1);
          }
          if (ses->flags&DEALT) {
               if (sameas("sau:Flip",name)) {
                    n=flip_deck(1);
                    prf("%d\t",!n);
                    hold_response();
                    return(1);
               }
               if (sameto("sau:Move",name)) {
                    n=client_move(name);
                    prf("%d\t",n);
                    hold_response();
                    if (n == WON) {
                         ses->flags&=~DEALT;
                         record_game(0);
                         dfaUpdate(ses);
                         setmem(ses,sizeof(struct player),0);
                    }
                    return(1);
               }
               if (sameas("sau:Undo",name)) {
                    n=undo_move();
                    prf("%d\t",n);
                    hold_response();
                    return(1);
               }
          }
          if (sameto("sau:Quit",name)) {
               quit_client(name);
               return(1);
          }
          if (HAS_MASTER() && doprog && sameas("sau:Proginfo",name)) {
               send_report();
               return(1);
          }
     }
     return(0);
}

GBOOL                              /*   0 = reject the request               */
client_write(                      /* the client writes a dynapak            */
struct saunam *dpknam,
UINT16 length,
void *value)
{
     int chan;
     char *name;
     struct player rec;
     struct saunam sau;

     if (stdchk(agtkey)) {
          begin_request();
          name=cnvs2d(dpknam);
          if (ses->flags&DEALT ||
              (sameto("sau:resetuser",name) && HAS_MASTER())) {
               if (sameto("sau:SendMsg",name)) {
                    prf(value);
                    notify("Message");
                    hold_response();
                    return(1);
               }
               if (sameto("sau:resetuser",name)) {
                    reset_player(&rec,value);
                    chan=find_user(value);
                    if (chan != -1) {
                         dfaGetEQ(get_session(chan),value,0);
                         prfmsg(KLONRSET);
                         if ((usroff(chan)->flags&ISGCSU) &&
                             !(usroff(chan)->flags&WSGCSU)) {
                              if (qroom(chan,3)) {
                                   cnvd2s(spr2("sa=%s;u=%s;:Reset user",
                                               "SFASOL",value),&sau);
                                   senddpk(chan,"SFASOL",3,&sau,-1,prfbuf,
                                           NULL);
                              }
                         }
                         else {
                              outprf(chan);
                         }
                    }
                    prf("%s",value);
                    hold_response();
                    return(1);
               }
          }
     }
     return(0);
}

int                                /*   NEWOK or the reason why not          */
new_game(                          /* the client wants a new game            */
char *name)
{
     int result;
     int forpot;

     forpot=atol(itemidx(name,1));
     if (forpot) {
          ses->flags|=FORPOT;
     }
     if (doprog) {
          if ((!IS_MASTER() && haskey(kforce)) || HAS_MASTER()) {
               result=NEWOK;
               if (forpot && HAS_MASTER()) {
                    if (can_afford(1)) {
                         charge_game();
                    }
                    else {
                         result=NEWCREDS;
                    }
               }
               if (haskey(kforce) && !IS_MASTER()) {
                    ses->flags&=~FORPOT;
               }
          }
          else if (!koption) {
               if (can_afford(1)) {
                    charge_game();
                    result=NEWOK;
               }
               else {
                    result=NEWPAY;
               }
          }
          else if (forpot) {
               if (can_afford(1)) {
                    charge_game();
                    result=NEWOK;
               }
               else {
                    result=NEWCREDS;
               }
          }
          else {
               result=NEWOK;
          }
     }
     else {
          result=NEWOK;
     }
     prf("%d\t",result);
     if (result) {
          deal_game();
          send_deal();
          ses->flags|=DEALT;
          ses->flags|=PLAYING;
     }
     return(result);
}

void
quit_client(                       /* the client stops: keep its settings    */
char *name)
{
     int save;
     int option;

     save=atol(itemidx(name,1));
     ses->faceclr=atol(itemidx(name,2));
     ses->textclr=atol(itemidx(name,3));
     ses->tableclr=atol(itemidx(name,4));
     ses->cardback=atol(itemidx(name,5));
     option=atol(itemidx(name,6));
     if (option) {
          ses->flags|=CLIOPT;
     }
     else {
          ses->flags&=~CLIOPT;
     }
     if (!regdemo) {
          end_game(!save);
     }
     setmem(ses,sizeof(struct player),0);
}

void
send_saved(void)                   /* the board of a saved game              */
{
     int i;
     int j;

     ses->flags|=SAVED;
     dfaAcqEQ(ses,usaptr->userid,0);
     prf("%d\t",ses->now.deckpos);
     for (i=0 ; i < NSTOCK ; i++) {
          prf("%d\t",client_card(ses->now.deck[i])-1);
     }
     for (i=0 ; i < NCOLUMNS ; i++) {
          prf("%d\t",ses->now.first[i]);
          for (j=0 ; j < COLSIZ ; j++) {
               prf("%d\t",client_card(ses->now.column[i][j])-1);
          }
     }
     for (i=0 ; i < NSUITS ; i++) {
          switch (i) {
          case 0:
               j=3;
               break;
          case 1:
               j=2;
               break;
          case 2:
               j=1;
               break;
          case 3:
               j=0;
               break;
          }
          prf("%d\t",ses->now.ace[j]);
     }
}

void
send_deal(void)                    /* the board of a new game                */
{
     int i;
     int j;

     for (i=0 ; i < NSTOCK ; i++) {
          prf("%d\t",client_card(ses->now.deck[i])-1);
     }
     for (i=0 ; i < NCOLUMNS ; i++) {
          for (j=0 ; j <= i ; j++) {
               prf("%d\t",client_card(ses->now.column[i][j])-1);
          }
     }
}

int                                /*   what move_card() says                */
client_move(                       /* a move of the client                   */
char *name)
{
     int from;
     int to;
     int result;

     from=atol(itemidx(name,1));
     to=atol(itemidx(name,2));
     if (to >= 8) {
          if (from == 7) {
               result=move_card('D','A',1);
          }
          else {
               result=move_card(from+'1','A',1);
          }
     }
     else {
          if (from == 7) {
               result=move_card('D',to+'1',1);
          }
          else {
               result=move_card(from+'1',to+'1',1);
          }
     }
     return(result);
}

void
send_topten(void)
{
     int rank;
     int more;
     struct player rec;

     rank=0;
     setmem(&rec,sizeof(struct player),0);
     if (dfaAcqHI(&rec,1) && rec.wins != 0) {
          do {
               rank++;
               if (rec.wins > 0) {
                    prf("%s\t%s\t%s\t",rec.userid,l2as(rec.wins),
                        l2as(rec.losses));
                    if (doprog) {
                         if (winner[rank-1] > 0) {
                              prf("%s\t",l2as(jackpot*winner[rank-1]/100));
                         }
                         else {
                              prf("%s\t","0");
                         }
                    }
                    else {
                         prf("%s\t","0");
                    }
               }
               else {              /* (sic) the prize of the next place      */
                    prf("%s\t%s\t%s\t%s\t","No One","0","0",
                        l2as(jackpot*winner[rank]/100));
                    break;
               }
               more=dfaQueryPR();
               if (more) {
                    dfaAbsRec(&rec,1);
               }
          } while (rank < NWINNERS && more);
     }
     while (rank < NWINNERS) {
          prf("%s\t%s\t%s\t%s\t","No One","0","0",
              l2as(jackpot*winner[rank++]/100));
     }
     hold_response();
}

void
notify(                            /* send an event to the client            */
char *event)
{
     struct saunam sau;

     if (qroom(usrnum,3)) {
          cnvd2s(spr2("sa=%s;u=%s;:%s","SFASOL",usaptr->userid,event),&sau);
          senddpk(usrnum,"SFASOL",3,&sau,-1,prfbuf,NULL);
     }
}

int
client_card(                       /* the number the client has for a card:  */
INT16 card)                        /*   its suits are in the other order     */
{
     if (card >= 1 && card <= 13) {
          return(card+=39);
     }
     if (card >= 14 && card <= 26) {
          return(card+=13);
     }
     if (card >= 27 && card <= 39) {
          return(card-=13);
     }
     if (card >= 40 && card <= 52) {
          return(card-=39);
     }
     return(0);
}

void
send_report(void)                  /* what the Sysop may know                */
{
     int i;
     long total=0L;
     long games;
     long hours=0L;
     long minutes=0L;

     for (i=0 ; i < NWINNERS ; i++) {
          total+=jackpot*winner[i]/100;
     }
     games=(jackpot-startpot)/(progchge == 0L ? 1L : progchge);
     hours=playtime*2/60;
     minutes=playtime*2%60;
     prf("%s\t%s\t%s\t%s\t%s\t%s\t%d\t%d",spr2("%ld",games),
         spr2("%ld",progchge),spr2("%ld",startpot),spr2("%ld",jackpot),
         spr2("%ld",total),
         spr2("%ld",jackpot-total-(dedstpot ? startpot : 0L)),(INT16)hours,
         (INT16)minutes);
     hold_response();
}
