/***************************************************************************
 *   SOLGAME.C                                                             *
 *                                                                         *
 *   Progressive Klondike Solitaire (Soft Arts Ltd.): the game itself.     *
 *   The cards and the moves, the board on the screen, the players'        *
 *   records and the monthly jackpot.                                      *
 ***************************************************************************/

#include "HOST.H"
#include <stddef.h>
#include "SFALIB.H"
#include "SFASOL.H"

#define REPSIZ   1000              /* longest jackpot report                 */

char *clrscn="\33[2J";
char *normal="\33[0;36;40m";
char report[REPSIZ];               /* what jackpot_report() returns          */

int
show_aces(void)                    /* the cards on the ace piles (ANSI)      */
{
     prf("\33[0;34;47m");
     if (ses->now.ace[0] > 0) {
          prf("\33[30m");
          prf("\33[8;2H");
          prf("%c%c",face_char(ses->now.ace[0]),suit_char('S'));
          prf("\33[10;6H");
          prf("%c%c",face_char(ses->now.ace[0]),suit_char('S'));
     }
     if (ses->now.ace[1] > 0) {
          prf("\33[31m");
          prf("\33[8;9H");
          prf("%c%c",face_char(ses->now.ace[1]),suit_char('H'));
          prf("\33[10;13H");
          prf("%c%c",face_char(ses->now.ace[1]),suit_char('H'));
     }
     if (ses->now.ace[2] > 0) {
          prf("\33[31m");
          prf("\33[12;2H");
          prf("%c%c",face_char(ses->now.ace[2]),suit_char('D'));
          prf("\33[14;6H");
          prf("%c%c",face_char(ses->now.ace[2]),suit_char('D'));
     }
     if (ses->now.ace[3] > 0) {
          prf("\33[30m");
          prf("\33[12;9H");
          prf("%c%c",face_char(ses->now.ace[3]),suit_char('C'));
          prf("\33[14;13H");
          prf("%c%c",face_char(ses->now.ace[3]),suit_char('C'));
     }
     prf("\33[19H");
     return(0);
}

int                                /*   0 = spades, hearts, diamonds, clubs  */
card_suit(
unsigned char card)
{
     int suit=3;

     if (card < 40) {
          suit=2;
     }
     if (card < 27) {
          suit=1;
     }
     if (card < 14) {
          suit=0;
     }
     return(suit);
}

int
remove_deck_card(void)             /* the deck's top card has been played    */
{
     unsigned char i;

     for (i=ses->now.deckpos-1 ; i < NSTOCK-1 ; i++) {
          ses->now.deck[i]=ses->now.deck[i+1];
          ses->now.deck[i+1]=0;
     }
     ses->now.deckpos--;
     if (ses->now.deckpos == 0) {
          ses->now.deckpos=3;
     }
     if (ses->now.deck[ses->now.deckpos-1] == 0) {
          ses->now.deckpos--;
     }
     if (ses->now.deck[ses->now.deckpos-1] == 0) {
          ses->now.deckpos--;
     }
     if (ses->now.deck[ses->now.deckpos-1] == 0) {
          ses->now.deckpos=0;
     }
     return(0);
}

int
can_afford(                        /* has he the credits for a game          */
int quiet)                         /*   0 = tell him if not                  */
{
     if (usaptr->creds > progchge) {
          return(1);
     }
     if (!quiet) {
          prfmsg(NOTNOUGH,l2as(progchge));
     }
     return(0);
}

void
charge_game(void)                  /* he pays for a game into the jackpot    */
{
     if (!regdemo) {
          rdedcrd(progchge,1);
          jackpot+=progchge;
     }
}

struct player *
get_session(                       /* the record of a channel                */
int chan)
{
     return((struct player *)ptrblok(sessions,chan));
}

int                                /*   1 = he is new                        */
find_player(                       /* get the user's record, or make one     */
int client)                        /*   1 = he has the client program        */
{
     int found;

     dfaSetBlk(soldat);
     found=dfaAcqEQ(ses,usaptr->userid,0);
     if (!found) {
          setmem(ses,sizeof(struct player),0);
          strcpy(ses->userid,usaptr->userid);
          ses->wins=0;
          ses->losses=0;
          ses->faceclr=0x00C0C0C0L;
          ses->textclr=0x00C0C0C0L;
          ses->tableclr=0x00004000L;
          ses->cardback=DEFBACK;
          if (!client) {
               if (usaptr->ansifl&ANSON) {
                    ses->flags|=ANSI;
               }
               else {
                    ses->flags|=ASCII;
               }
          }
          dfaInsert(ses);
          dfaGetEQ(ses,usaptr->userid,0);
          dfaRstBlk();
          return(1);
     }
     dfaRstBlk();
     return(0);
}

void
reset_player(                      /* a new record for a player              */
struct player *p,
char *userid)
{
     setmem(p,sizeof(struct player),0);
     strcpy(p->userid,userid);
     p->wins=0;
     p->losses=0;
     p->faceclr=0x00C0C0C0L;
     p->textclr=0x00C0C0C0L;
     p->tableclr=0x00004000L;
     p->cardback=DEFBACK;
     dfaSetBlk(accbb);
     dfaAcqEQ(NULL,userid,0);
     if (((struct usracc *)accbb->data)->ansifl&ANSON) {
          p->flags|=ANSI;
     }
     else {
          p->flags|=ASCII;
     }
     dfaRstBlk();
     dfaSetBlk(soldat);
     if (dfaAcqEQ(NULL,userid,0)) {
          dfaUpdate(p);
     }
     else {
          dfaInsert(p);
     }
     dfaRstBlk();
}

int
deal_game(void)                    /* shuffle and deal                       */
{
     int sum=0;
     int i,j,n;
     unsigned char pack[DECKSIZ];
     unsigned char cards[DECKSIZ];

     for (i=0 ; i < DECKSIZ ; i++) {
          pack[i]=i+1;
     }
     for (i=0 ; i < DECKSIZ ; i++) {
          cards[i]=pack[n=rand()%(DECKSIZ-i)];
          pack[n]=pack[DECKSIZ-1-i];
          pack[DECKSIZ-1-i]=0;
     }
     for (i=0 ; i < DECKSIZ ; i++) {
          sum+=cards[i];
     }
     if (sum != DECKSIZ*(DECKSIZ+1)/2) {
          belper(800);
          printf("\a");
     }
     for (i=0 ; i < NSTOCK ; i++) {
          ses->now.deck[i]=cards[i];
     }
     n=1;
     for (i=0 ; i < NCOLUMNS ; i++) {
          for (j=0 ; j <= i ; j++) {
               ses->now.column[i][j]=cards[NSTOCK-1+n];
               n++;
          }
     }
     for (i=0 ; i < NCOLUMNS ; i++) {
          ses->now.first[i]=i+1;
     }
     ses->now.deckpos=3;
     for (i=0 ; i < NSUITS ; i++) {
          ses->now.ace[i]=0;
     }
     return(0);
}

int                                /*   0 = there is none                    */
undo_move(void)                    /* take the last move back                */
{
     unsigned char i;
     unsigned char j;

     if (!(ses->flags&CANUNDO)) {
          return(0);
     }
     ses->flags&=~CANUNDO;
     for (i=0 ; i < NSUITS ; i++) {
          ses->now.ace[i]=ses->undo.ace[i];
     }
     ses->now.deckpos=ses->undo.deckpos;
     for (i=0 ; i < NCOLUMNS ; i++) {
          ses->now.first[i]=ses->undo.first[i];
     }
     for (i=0 ; i < NSTOCK ; i++) {
          ses->now.deck[i]=ses->undo.deck[i];
     }
     for (i=0 ; i < NCOLUMNS ; i++) {
          for (j=0 ; j < COLSIZ ; j++) {
               ses->now.column[i][j]=ses->undo.column[i][j];
          }
     }
     return(1);
}

int
end_game(                          /* he stops playing                       */
int lost)                          /*   0 = he keeps the game for later      */
{
     if (lost == 0) {
          ses->flags|=SAVED;
     }
     else {
          ses->flags&=~SAVED;
          record_game(1);
     }
     ses->flags&=~DEALT;
     ses->flags&=~PLAYING;
     if (sameas(ses->userid,usaptr->userid) &&
         dfaAcqEQ(NULL,ses->userid,0)) {
          dfaUpdate(ses);
     }
     return(0);
}

int
record_game(                       /* count a game and clear the board       */
int lost)
{
     if (!doprog || ses->flags&FORPOT) {
          if (lost) {
               ses->losses++;
          }
          else {
               ses->wins++;
          }
     }
     ses->flags&=~FORPOT;
     setmem(&ses->now,sizeof(struct player)-offsetof(struct player,now),0);
     if (dfaAcqEQ(NULL,ses->userid,0)) {
          dfaUpdate(ses);
     }
     return(0);
}

int                                /*   1 = no cards left                    */
flip_deck(                         /* three more cards from the deck         */
int client)
{
     ses->moves++;
     if (ses->now.deckpos == 0) {
          if (!client) {
               prfmsg(DECKGONE);
               outprf(usrnum);
          }
          return(1);
     }
     save_undo();
     if (ses->now.deckpos > NSTOCK-3) {
          ses->now.deckpos=3;
     }
     else {
          ses->now.deckpos=ses->now.deckpos+3;
          if (ses->now.deck[ses->now.deckpos-1] == 0) {
               ses->now.deckpos--;
          }
          if (ses->now.deck[ses->now.deckpos-1] == 0) {
               ses->now.deckpos--;
          }
          if (ses->now.deck[ses->now.deckpos-1] == 0) {
               ses->now.deckpos=3;
          }
          if (ses->now.deck[ses->now.deckpos-1] == 0) {
               ses->now.deckpos--;
          }
          if (ses->now.deck[ses->now.deckpos-1] == 0) {
               ses->now.deckpos--;
          }
          if (ses->now.deck[ses->now.deckpos-1] == 0) {
               ses->now.deckpos=0;
          }
     }
     if (!client) {
          if (!(ses->flags&ANSI)) {
               show_board();
          }
          else {
               show_deck();
          }
     }
     return(0);
}

int
save_undo(void)                    /* keep the board as it is                */
{
     int i;
     int j;

     ses->flags|=CANUNDO;
     for (i=0 ; i < NSUITS ; i++) {
          ses->undo.ace[i]=ses->now.ace[i];
     }
     ses->undo.deckpos=ses->now.deckpos;
     for (i=0 ; i < NCOLUMNS ; i++) {
          ses->undo.first[i]=ses->now.first[i];
     }
     for (i=0 ; i < NSTOCK ; i++) {
          ses->undo.deck[i]=ses->now.deck[i];
     }
     for (i=0 ; i < NCOLUMNS ; i++) {
          for (j=0 ; j < COLSIZ ; j++) {
               ses->undo.column[i][j]=ses->now.column[i][j];
          }
     }
     return(0);
}

unsigned char
suit_letter(                       /* suit of a card as it is shown          */
unsigned char card)
{
     unsigned char c;
     unsigned char suit;

     c=' ';
     if (card == 0) {
          return(c);
     }
     c='C';
     suit=card_suit(card);
     if (suit == 0) {
          c='S';
     }
     if (suit == 1) {
          c='H';
     }
     if (suit == 2) {
          c='D';
     }
     return(suit_char(c));
}

unsigned char
suit_char(                         /* a suit's letter, or its IBM symbol     */
unsigned char c)
{
     if (!(ses->flags&SYMBOLS)) {
          return(c);
     }
     if (c == 'S') {
          return(6);
     }
     if (c == 'H') {
          return(3);
     }
     if (c == 'D') {
          return(4);
     }
     return(5);
}

unsigned char
face_char(                         /* face of a card as it is shown          */
unsigned char card)
{
     unsigned char c;

     if (card == 0) {
          c=' ';
     }
     else {
          c=(card-1)%13+1;
          if (c == 10) {
               c='T';
          }
          else if (c == 11) {
               c='J';
          }
          else if (c == 12) {
               c='Q';
          }
          else if (c == 13) {
               c='K';
          }
          else if (c == 1) {
               c='A';
          }
          else {
               c+='0';
          }
     }
     return(c);
}

int
put_card(                          /* put a card at the end of a column      */
unsigned char column,
unsigned char card)
{
     int i;

     if (ses->now.column[column][0] == 0) {
          ses->now.column[column][0]=card;
          ses->now.first[column]=1;
     }
     else {
          for (i=0 ; i < COLSIZ ; i++) {
               if (ses->now.column[column][i] == 0) {
                    ses->now.column[column][i]=card;
                    card=0;
               }
          }
     }
     return(0);
}

void
sol_dlarou(                        /* an account is deleted                  */
char *userid)
{
     dfaSetBlk(soldat);
     if (dfaAcqEQ(NULL,userid,0)) {
          dfaDelete();
     }
     dfaRstBlk();
}

void
sol_mcurou(void)                   /* cleanup: on the 1st, pay the jackpot   */
{
     FILE *fp=NULL;
     struct player *p;
     char *suffix;
     int rank=0;
     int color;
     int unused;
     int more;
     long amount;
     long total=0L;
     struct player rec;
     struct {
          char wins[10];
          char losses[10];
          char userid[UIDSIZ];
     } line;

     setmbk(solmb);
     dfaSetBlk(soldat);
     if (doprog && sameto("01-",ncedat(today()))) {
          p=&rec;
          setmem(p,sizeof(struct player),0);
          shocst("KLONDIKE SOLITAIRE","Awarding Progressive Jackpots");
          if (dfaAcqHI(p,1) && p->wins != 0) {
               fp=fopen("SFASOLIT.1","wb");
               if (fp == NULL) {
                    shocst("KLONDIKE SOLITAIRE","Error opening report #1!");
                    return;
               }
               fprintf(fp,replace_char(getmsg(REP1HDR),'\r','\n'),
                       ncdate(today()));
               do {
                    setmem(&line,sizeof(line),0);
                    strcpy(line.wins,l2as(p->wins));
                    strcpy(line.losses,l2as(p->losses));
                    strcpy(line.userid,p->userid);
                    switch (++rank) {
                    case 1:
                         color=34;
                         suffix="st";
                         break;
                    case 2:
                         color=31;
                         suffix="nd";
                         break;
                    case 3:
                         color=37;
                         suffix="rd";
                         break;
                    default:
                         color=33;
                         suffix="th";
                    }
                    if (atol(line.wins) > 0L) {
                         amount=jackpot*winner[rank-1]/100;
                         if (amount > 0L) {
                              if (actualcr) {
                                   addcrd(p->userid,l2as(amount),realcred);
                              }
                              total+=amount;
                         }
                         fprintf(fp,replace_char(getmsg(REPLINE),'\r','\n'),
                                 color,rank,suffix,p->userid,
                                 amount == 0L ? "" : l2as(amount),
                                 amount == 0L ? "" : " credits awarded");
                    }
                    else {
                         fprintf(fp,replace_char(getmsg(REPLINE2),'\r','\n'),
                                 color,rank,suffix);
                    }
                    more=dfaQueryPR();
                    if (more) {
                         dfaAbsRec(p,1);
                    }
               } while (rank < NWINNERS && more);
               fprintf(fp,replace_char(getmsg(REP1FTR),'\r','\n'));
               fclose(fp);
               fp=fopen("SFASOLIT.2","wb");
               if (fp == NULL) {
                    shocst("KLONDIKE SOLITAIRE","Error opening report #2!");
                    return;
               }
               fprintf(fp,"%s",replace_char(jackpot_report(),'\r','\n'));
               fprintf(fp,"\nTotal credits awarded: %s\n\n",l2as(total));
               rank=-1;
               while (rank != 0) {
                    if (rank == -1) {
                         rank=dfaAcqLO(p,0);
                    }
                    else {
                         rank=dfaAcqGT(p,p->userid,0);
                    }
                    if (rank != 0) {
                         unused=0;
                         if (p->flags&FORPOT) {
                              p->flags&=~FORPOT;
                              fprintf(fp,"%s had an unfinished progressive "
                                         "game\n",p->userid);
                         }
                         if (!(p->flags&SAVED)) {
                              unused=1;
                         }
                         else {
                              p->wins=0;
                              p->losses=0;
                         }
                         if (dfaAcqEQ(NULL,p->userid,0)) {
                              if (unused) {
                                   dfaDelete();
                                   fprintf(fp,"%s record deleted - inactive\n",
                                           p->userid);
                              }
                              else {
                                   dfaUpdate(p);
                                   fprintf(fp,"%s record updated - score "
                                              "erased\n",p->userid);
                              }
                         }
                    }
               }
               fclose(fp);
               unlink("SFASOL.PRG");
          }
          else {
               shocst("KLONDIKE SOLITAIRE","No Jackpots!");
          }
     }
     dfaRstBlk();
     rstmbk();
}

char *
jackpot_report(void)               /* what the Sysop may know                */
{
     long total=0L;
     long games;
     long hours=0L;
     long minutes=0L;
     int i;

     for (i=0 ; i < NWINNERS ; i++) {
          total+=jackpot*winner[i]/100;
     }
     setmem(report,sizeof(report),0);
     games=(jackpot-startpot)/(progchge == 0L ? 1L : progchge);
     hours=playtime*2/60;
     minutes=playtime*2%60;
     sprintf(report,getmsg(PROGINFO),games,games == 1L ? "" : "s",progchge,
             startpot,jackpot,total,jackpot-total-(dedstpot ? startpot : 0L),
             hours,hours == 1L ? "" : "s",minutes,minutes == 1L ? "" : "s");
     return(report);
}

int                                /*   1 = yes                              */
fits_on(                           /* may this card go on that one           */
unsigned char card,
unsigned char other)
{
     if (card >= 2 && card <= 12) {
          if (other-card == 14 || other-card == 27) {
               return(1);
          }
     }
     else if (card >= 15 && card <= 25) {
          if (other < 14 && card-other == 12) {
               return(1);
          }
          if (other > 41 && other-card == 27) {
               return(1);
          }
     }
     else if (card >= 28 && card <= 38) {
          if (other < 14 && card-other == 25) {
               return(1);
          }
          if (other > 41 && other-card == 14) {
               return(1);
          }
     }
     else if (card >= 41 && card <= 51) {
          if (card-other == 12 || card-other == 25) {
               return(1);
          }
     }
     return(0);
}

int                                /*   0 = the column is empty              */
bottom_card(                       /* the last card of a column              */
unsigned char column)
{
     unsigned char card=0;
     int i;

     if (ses->now.first[column] == 0) {
          return(0);
     }
     for (i=COLSIZ-1 ; i >= 0 ; i--) {
          card=ses->now.column[column][i];
          if (card != 0) {
               break;
          }
     }
     return(card);
}

int                                /*   0 = not allowed                      */
move_stack(                        /* move cards from a column to another    */
int from,
int to,
int client)
{
     int target;
     int pos;
     int i;

     if (ses->now.first[from] == 0) {
          return(0);
     }
     target=bottom_card(to);
     if (target == 0) {
          if (card_rank(ses->now.column[from][ses->now.first[from]-1]) != KING) {
               return(0);
          }
          save_undo();
          pos=ses->now.first[from];
          move_cards(from,to,pos,client);
          return(1);
     }
     else {
          pos=0;
          for (i=COLSIZ ; i >= ses->now.first[from] ; i--) {
               if (fits_on(ses->now.column[from][i-1],target)) {
                    pos=i;
               }
          }
          if (pos == 0) {
               return(0);
          }
          save_undo();
          move_cards(from,to,pos,client);
          return(1);
     }
}

int
fix_board(void)                    /* put a board right that has a hole, or  */
{                                  /*   the same card twice                  */
     int i;
     int j;
     int card;

     for (i=0 ; i < DECKSIZ ; i++) {
          missing[i]=1;
     }
     for (i=0 ; i < NSUITS ; i++) {
          for (j=0 ; j < ses->now.ace[i] ; j++) {
               missing[i*13+j]=0;
          }
     }
     for (i=0 ; i < NCOLUMNS ; i++) {
          for (j=0 ; j < COLSIZ ; j++) {
               card=ses->now.column[i][j];
               if (card != 0) {
                    if (missing[card-1] == 0) {
                         ses->now.column[i][j]=LOSTCARD;
                    }
                    else {
                         missing[card-1]=0;
                    }
               }
          }
     }
     for (i=0 ; i < NSTOCK ; i++) {
          card=ses->now.deck[i];
          if (card != 0) {
               if (missing[card-1] == 0) {
                    ses->now.deck[i]=LOSTCARD;
               }
               else {
                    missing[card-1]=0;
               }
          }
     }
     for (i=0 ; i < NCOLUMNS ; i++) {
          for (j=0 ; j < COLSIZ ; j++) {
               if (ses->now.column[i][j] == LOSTCARD) {
                    ses->now.column[i][j]=lost_card();
               }
          }
     }
     for (i=0 ; i < NCOLUMNS ; i++) {
          for (j=0 ; j < COLSIZ-1 ; j++) {
               if (ses->now.column[i][j] == 0) {
                    ses->now.column[i][j]=ses->now.column[i][j+1];
                    ses->now.column[i][j+1]=0;
               }
          }
     }
     for (i=0 ; i < NSTOCK ; i++) {
          if (ses->now.deck[i] == LOSTCARD) {
               ses->now.deck[i]=lost_card();
          }
     }
     for (i=0 ; i < NSTOCK-1 ; i++) {
          if (ses->now.deck[i] == 0) {
               ses->now.deck[i]=ses->now.deck[i+1];
               ses->now.deck[i+1]=0;
          }
     }
     return(0);
}

int                                /*   0 = ace, KING = king                 */
card_rank(
unsigned char card)
{
     return((card-1)%13);
}

int
move_cards(                        /* move the end of a column, and show it  */
int from,
int to,
int pos,                           /*   the first card that moves, from 1    */
int client)
{
     int i;
     int count=0;

     for (i=COLSIZ ; i >= ses->now.first[from] ; i--) {
          if (ses->now.column[from][i-1] != 0) {
               count++;
          }
     }
     if (!client && ses->flags&ANSI) {
          erase_cards(from,count);
     }
     for (i=pos ; i <= COLSIZ ; i++) {
          if (ses->now.column[from][i-1] != 0) {
               put_card(to,ses->now.column[from][i-1]);
               ses->now.column[from][i-1]=0;
          }
     }
     if (ses->now.column[from][ses->now.first[from]-1] == 0) {
          ses->now.first[from]--;
     }
     fix_board();
     if (!client && ses->flags&ANSI) {
          show_column(from);
          show_column(to);
     }
     return(0);
}

int
drop_card(                         /* take the last card off a column        */
int column,
int client)
{
     int i;

     for (i=COLSIZ-1 ; i >= 0 ; i--) {
          if (ses->now.column[column][i] != 0) {
               ses->now.column[column][i]=0;
               break;
          }
     }
     while (ses->now.column[column][ses->now.first[column]-1] == 0 &&
            ses->now.first[column] != 0) {
          ses->now.first[column]--;
     }
     if (!client && ses->flags&ANSI) {
          show_column(column);
     }
     return(0);
}

int                                /*   0 = not allowed                      */
move_to_ace(                       /* move a column's last card to its pile  */
int from,
int client)
{
     unsigned char card;
     unsigned char suit;
     unsigned char rank;

     card=bottom_card(from);
     if (card == 0) {
          return(0);
     }
     suit=card_suit(card);
     rank=card_rank(card);
     if (ses->now.ace[suit] != rank) {
          return(0);
     }
     save_undo();
     ses->now.ace[suit]++;
     drop_card(from,client);
     fix_board();
     return(1);
}

int                                /*   0 = not allowed                      */
move_from_deck(                    /* play the deck's top card               */
int to,                            /*   a column, or 'A' = its ace pile      */
int client)
{
     unsigned char card;
     unsigned char other;
     unsigned char suit;
     unsigned char rank;
     unsigned char othsuit;
     unsigned char othrank;

     if (ses->now.deckpos < 1) {
          return(0);
     }
     card=ses->now.deck[ses->now.deckpos-1];
     suit=card_suit(card);
     rank=card_rank(card);
     if (to == 'A') {
          if (ses->now.ace[suit] != rank) {
               return(0);
          }
          save_undo();
          ses->now.ace[suit]++;
          remove_deck_card();
          fix_board();
          return(1);
     }
     other=bottom_card(to);
     suit=card_suit(card);
     rank=card_rank(card);
     if (other == 0) {
          if (rank != KING) {
               return(0);
          }
          save_undo();
          remove_deck_card();
          put_card(to,card);
          fix_board();
          if (!client) {
               show_column(to);
          }
          return(1);
     }
     othsuit=card_suit(other);
     othrank=card_rank(other);
     if (((suit == 0 || suit == 3) && (othsuit == 1 || othsuit == 2)) ||
         ((suit == 1 || suit == 2) && (othsuit == 0 || othsuit == 3))) {
          if (rank == 0) {
               return(0);
          }
          if (rank+1 != othrank) {
               return(0);
          }
          save_undo();
          remove_deck_card();
          put_card(to,card);
          if (!client && ses->flags&ANSI) {
               show_column(to);
          }
          fix_board();
          return(1);
     }
     return(0);
}

int                                /*   1 = yes                              */
check_win(                         /* are all cards face up                  */
int client)
{
     int won=1;
     int i;

     for (i=0 ; i < NCOLUMNS ; i++) {
          if (ses->now.first[i] > 1) {
               won=0;
          }
     }
     if (ses->now.deckpos > 0) {
          won=0;
     }
     if (won && !client) {
          if (ses->flags&ANSI) {
               prf("\33[0;36;40m");
               prf("\33[19H");
          }
          prfmsg(usrptr->substt=YOUWIN);
     }
     return(won);
}

int                                /*   0 = not allowed, WON = he has won    */
move_card(                         /* do a move and show the board           */
int from,                          /*   '1' to '7', or 'D' = the deck        */
int to,                            /*   '1' to '7', or 'A' = the ace piles   */
int client)
{
     int won;

     ses->moves++;
     if (!((to >= '1' && to <= '7') || to == 'A')) {
          return(0);
     }
     if (!((from >= '1' && from <= '7') || from == 'D')) {
          return(0);
     }
     if (to >= '1' && to <= '7') {
          to-='1';
     }
     if (from >= '1' && from <= '7') {
          from-='1';
     }
     if (from == to) {
          if (!client) {
               prfmsg(NOTOSELF);
          }
          return(0);
     }
     if (from == 'D') {
          if (!move_from_deck(to,client)) {
               return(0);
          }
          if (!client && !(ses->flags&ANSI)) {
               show_board();
          }
          else if (!client) {
               show_deck();
               if (to == 'A') {
                    show_aces();
               }
          }
          won=check_win(client);
          if (won) {
               ses->flags&=~SAVED;
               return(WON);
          }
          return(1);
     }
     if (to == 'A') {
          if (!move_to_ace(from,client)) {
               return(0);
          }
          if (!client && !(ses->flags&ANSI)) {
               show_board();
          }
          else if (!client) {
               show_aces();
          }
          won=check_win(client);
          if (won) {
               ses->flags&=~SAVED;
               return(WON);
          }
          return(1);
     }
     if (!move_stack(from,to,client)) {
          return(0);
     }
     if (!client && !(ses->flags&ANSI)) {
          show_board();
     }
     won=check_win(client);
     if (won) {
          ses->flags&=~SAVED;
          return(WON);
     }
     return(1);
}

int                                /*   0 = none                             */
lost_card(void)                    /* a card that is nowhere on the board    */
{
     int i;

     for (i=0 ; i < DECKSIZ ; i++) {
          if (missing[i] != 0) {
               missing[i]=0;
               prf("\a");
               return(i+1);
          }
     }
     return(0);
}

int
show_deck(void)                    /* the deck's open cards (ANSI)           */
{
     prf("\33[0;34;47m");
     if (ses->now.deckpos > 2) {
          prfmsg(DECKLIN3);
     }
     if (ses->now.deckpos == 2) {
          prfmsg(DECKLIN2);
     }
     if (ses->now.deckpos == 1) {
          prfmsg(DECKLIN1);
     }
     if (ses->now.deckpos == 0) {
          prfmsg(DECKLIN0);
          return(0);
     }
     if (ses->now.deckpos > 2) {
          prf("\33[2;2H");
          show_color(ses->now.deck[ses->now.deckpos-3]);
          prf("%c%c",face_char(ses->now.deck[ses->now.deckpos-3]),
              suit_letter(ses->now.deck[ses->now.deckpos-3]));
          if (ses->now.deckpos == 3) {
               prf("\33[0;34;47m");
               prf("\33[3;2H*");
          }
     }
     if (ses->now.deckpos > 1) {
          prf("\33[2;5H");
          show_color(ses->now.deck[ses->now.deckpos-2]);
          prf("%c%c",face_char(ses->now.deck[ses->now.deckpos-2]),
              suit_letter(ses->now.deck[ses->now.deckpos-2]));
     }
     prf("\33[2;8H");
     show_color(ses->now.deck[ses->now.deckpos-1]);
     prf("%c%c",face_char(ses->now.deck[ses->now.deckpos-1]),
         suit_letter(ses->now.deck[ses->now.deckpos-1]));
     prf("\33[4;12H");
     prf("%c%c",face_char(ses->now.deck[ses->now.deckpos-1]),
         suit_letter(ses->now.deck[ses->now.deckpos-1]));
     prf("\33[19H");
     return(0);
}

int
show_color(                        /* black or red, for this card (ANSI)     */
unsigned char card)
{
     unsigned char suit;

     if (card != 0) {
          suit=card_suit(card);
          if (suit == 0 || suit == 3) {
               prf("\33[30m");
          }
          if (suit == 1 || suit == 2) {
               prf("\33[31m");
          }
     }
     return(0);
}

int
show_board(void)                   /* the whole board                        */
{
     unsigned char aces[NSUITS][2];/* the last card on each ace pile         */
     unsigned char top[3][2];      /* the deck's open cards                  */
     unsigned char down[NCOLUMNS]; /* digits: cards face down                */
     int blanks;                   /* columns with nothing left to draw      */
     int i;
     int j;
     int n;
     unsigned char height[NCOLUMNS];
     unsigned char cards[NCOLUMNS][NSHOWN];  /* the open cards               */

     for (i=0 ; i < NSUITS ; i++) {
          aces[i][0]=face_char(ses->now.ace[i]);
          if (aces[i][0] != ' ') {
               aces[i][1]=suit_letter(i*13+1);
          }
          else {
               aces[i][1]=' ';
          }
     }
     for (i=0 ; i < NCOLUMNS ; i++) {
          height[i]=0;
          for (j=0 ; j < NSHOWN ; j++) {
               cards[i][j]=0;
          }
          if (ses->now.first[i] != 0) {
               for (j=ses->now.first[i]-1,n=0 ; n < NSHOWN ; j++,n++) {
                    cards[i][n]=ses->now.column[i][j];
               }
          }
     }
     while (ses->now.deck[ses->now.deckpos-1] == 0 && ses->now.deckpos > 0) {
          ses->now.deckpos--;
     }
     if (ses->now.deckpos == 0) {
          top[0][0]='N';
          top[0][1]='o';
          top[1][0]='M';
          top[1][1]='o';
          top[2][0]='r';
          top[2][1]='e';
     }
     else {
          for (i=0 ; i < 3 ; i++) {
               if (ses->now.deckpos-1-i < 0) {
                    top[2-i][0]=' ';
                    top[2-i][1]=' ';
               }
               else {
                    top[2-i][0]=face_char(ses->now.deck[ses->now.deckpos-1-i]);
                    top[2-i][1]=suit_letter(ses->now.deck[ses->now.deckpos-1-i]);
               }
          }
     }
     for (i=0 ; i < NCOLUMNS ; i++) {
          if (ses->now.first[i] < 2) {
               down[i]='0';
          }
          else {
               down[i]=ses->now.first[i]-1+'0';
          }
     }
     if (ses->flags&ASCII) {
          for (i=0 ; i < NCOLUMNS ; i++) {
               height[i]=1;
               for (j=1 ; j < NSHOWN ; j++) {
                    if (cards[i][j] != 0) {
                         height[i]++;
                    }
               }
          }
          prfmsg(ASCIDESK,top[0][0],top[0][1],top[1][0],top[1][1],top[2][0],
                 top[2][1],aces[0][0],aces[0][1],aces[1][0],aces[1][1],
                 aces[2][0],aces[2][1],aces[3][0],aces[3][1],
                 ses->now.deckpos == 3 ? '*' : ' ',top[2][0],top[2][1],
                 aces[0][0],aces[0][1],aces[1][0],aces[1][1],aces[2][0],
                 aces[2][1],aces[3][0],aces[3][1],down[0],down[1],down[2],
                 down[3],down[4],down[5],down[6]);
          send_output();
          for (j=0 ; j < NSHOWN ; j++) {
               blanks=0;
               prf("\n");
               for (i=0 ; i < NCOLUMNS ; i++) {
                    if (height[i] > j+1) {
                         prf("I%c%c____I ",face_char(cards[i][j]),
                             suit_letter(cards[i][j]));
                    }
                    if (height[i] == j+1) {
                         prf("I%c%c    I ",face_char(cards[i][j]),
                             suit_letter(cards[i][j]));
                    }
                    if (j > 0 && height[i] == j) {
                         prf("I      I ");
                    }
                    if (j > 1 && height[i] == j-1) {
                         prf("I    %c%cI ",face_char(cards[i][j-2]),
                             suit_letter(cards[i][j-2]));
                    }
                    if (j > 2 && height[i] == j-2) {
                         prf(" ------  ");
                    }
                    if (j > 3 && height[i] < j-2) {
                         prf("         ");
                         blanks++;
                    }
               }
               if (blanks == NCOLUMNS) {
                    clrprf();
               }
               else {
                    send_output();
               }
          }
          for (j=NSHOWN ; j < NSHOWN+3 ; j++) {
               blanks=0;
               prf("\n");
               for (i=0 ; i < NCOLUMNS ; i++) {
                    if (j > 0 && height[i] == j) {
                         prf("I      I ");
                    }
                    if (j > 1 && height[i] == j-1) {
                         prf("I    %c%cI ",face_char(cards[i][j-2]),
                             suit_letter(cards[i][j-2]));
                    }
                    if (j > 2 && height[i] == j-2) {
                         prf(" ------  ");
                    }
                    if (j > 3 && height[i] < j-2) {
                         prf("         ");
                         blanks++;
                    }
               }
               if (blanks == NCOLUMNS) {
                    clrprf();
               }
               else {
                    send_output();
               }
          }
          prf("\n");
     }
     if (ses->flags&SHORT) {
          prfmsg(SHRTDESK,top[0][0],top[0][1],top[1][0],top[1][1],top[2][0],
                 top[2][1],aces[0][0],aces[0][1],aces[1][0],aces[1][1],
                 aces[2][0],aces[2][1],aces[3][0],aces[3][1],
                 ses->now.deckpos == 3 ? '*' : ' ',down[0],down[1],down[2],
                 down[3],down[4],down[5],down[6]);
          for (j=0 ; j < NSHOWN ; j++) {
               n=0;
               for (i=0 ; i < NCOLUMNS ; i++) {
                    n+=cards[i][j];
               }
               if (n > 0) {
                    for (i=0 ; i < NCOLUMNS ; i++) {
                         prf("  %c%c",face_char(cards[i][j]),
                             suit_letter(cards[i][j]));
                    }
                    prf("\n");
               }
          }
     }
     if (ses->flags&ANSI) {
          prf(normal);
          prf(clrscn);
          show_deck();
          prfmsg(ACESTACK);
          show_aces();
          send_output();
          prfmsg(ANSITCOL,down[0],down[1],down[2],down[3],down[4],down[5],
                 down[6]);
          for (i=0 ; i < NCOLUMNS ; i++) {
               show_column(i);
          }
          prf(normal);
     }
     return(0);
}

int
show_column(                       /* one column of the board (ANSI)         */
unsigned char column)
{
     int i;                        /* index, then 1 = all cards are shown    */
     int n;
     int pos;
     unsigned char cards[NSHOWN];

     prf("\33[0;34;47m");
     prf("\33[4;%dH",column*9+17);
     for (i=0 ; i < NSHOWN ; i++) {
          cards[i]=0;
     }
     if (ses->now.first[column] != 0) {
          for (n=0,pos=ses->now.first[column]-1 ; n >= 0 && n < NSHOWN ;
               pos++,n++) {
               cards[n]=ses->now.column[column][pos];
          }
          n=0;
          i=0;
          while (i == 0) {
               prf("│");
               show_color(cards[n]);
               prf("%c%c",face_char(cards[n]),suit_letter(cards[n]));
               if (n == 0) {
                    prf("\33[34;47m    │\33[B\33[8D");
               }
               else {
                    prf("\33[34;47m\33[A____\33[B\33[4D    │\33[B\33[8D");
               }
               n++;
               if (cards[n] == 0 || n == NSHOWN) {
                    i=1;
               }
          }
          prf("\33[0;34;47m│      │\33[B\33[8D│    ");
          n--;
          show_color(cards[n]);
          prf("%c%c",face_char(cards[n]),suit_letter(cards[n]));
          prf("\33[0;34;47m│\33[B\33[8D└──────┘\33[B\33[8D"
              "\33[36;40m        ");
     }
     else {
          prf("│  ");
          prf("\33[34;47m    │\33[B\33[8D");
          prf("\33[0;34;47m│      │\33[B\33[8D│    ");
          prf("  ");
          prf("\33[0;34;47m│\33[B\33[8D└──────┘\33[B\33[8D"
              "\33[36;40m        ");
     }
     prf("\33[2;%dH\33[0;33;40m",column*9+18);
     n=ses->now.first[column];
     if (n == 0) {
          n=1;
     }
     n--;
     prf("%c",n+'0');
     prf("\33[19H");
     outprf(usrnum);
     prf("");
     return(0);
}

int
erase_cards(                       /* wipe the end of a column (ANSI)        */
int column,
int count)
{
     int i;

     prf("\33[%d;%dH",count+6,column*9+17);
     prf("\33[0;36;40m");
     count+=3;
     for (i=0 ; i < count ; i++) {
          prf("        \33[A\33[8D");
     }
     return(0);
}

char *
replace_char(                      /* replace a character in a text          */
char *text,
char from,
char to)
{
     int i;
     char *s;

     for (i=0 ; i < strlen(text) ; i++) {
          if (text[i] == from) {
               text[i]=to;
          }
     }
     s=text;
     return(s);
}

void
show_message(                      /* prfmsg() without the end of its line   */
int msg)
{
     char *start;
     char *p;

     start=prfptr;
     switch (msg) {                /* no message needs arguments here        */
     default:
          prfmsg(msg);
     }
     if (prfptr > start) {
          p=prfptr-1;
          if (!isspace(*p) && *p != ':' && *p != '\b') {
               *p='\0';
          }
     }
}

int
count_players(void)                /* users who are in the game              */
{
     int i;
     int count=0;
     struct player *p;

     for (i=0 ; i < nterms ; i++) {
          if (usroff(i)->usrcls == ACTUSR) {
               p=get_session(i);
               if (p->flags&PLAYING) {
                    count++;
               }
          }
     }
     return(count);
}

void
timer(void)                        /* every two minutes: count the time      */
{
     int i;
     int any=0;
     struct player *p;

     for (i=0 ; i < nterms ; i++) {
          p=get_session(i);
          if (p->flags&PLAYING) {
               playtime++;
               any=1;
          }
     }
     if (any) {
          save_jackpot();
     }
     rtkick(TICK,timer);
}

void
save_jackpot(void)                 /* write SFASOL.PRG                       */
{
     FILE *fp=NULL;

     fp=fopen("sfasol.prg","wt");
     if (fp != NULL) {
          fprintf(fp,"%ld\n%ld\n",jackpot,playtime);
          fclose(fp);
     }
     else {
          shocst("SFASOL ERROR","Can't open a Logfile for write");
     }
}

void
send_output(void)                  /* send what is in prfbuf                 */
{
#ifdef MBBS6
     btupbc(usrnum,0);             /* no pause at the end of a screen        */
#endif
     outprf(usrnum);
#ifdef MBBS6
     btupbc(usrnum,20);
#endif
}

char *
txv_name(void)                     /* text variable SFASOL_MODNAM            */
{
     return(modname);
}

char *
txv_jackpot(void)                  /* text variable SFASOL_JACKPT            */
{
     return(spr2("%ld",jackpot));
}
