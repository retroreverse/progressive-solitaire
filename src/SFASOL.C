/***************************************************************************
 *   SFASOL.C                                                              *
 *                                                                         *
 *   Progressive Klondike Solitaire (Soft Arts Ltd.): start-up, the menu   *
 *   and the commands a user types during a game.                          *
 ***************************************************************************/

#include "HOST.H"
#include <time.h>
#include "SFALIB.H"
#include "SFASOL.H"

GBOOL sol_sttrou(void);
void start_play(void);
int menu_choice(void);
int choose_graphics(void);
int show_prompt(void);
int clear_prompt(void);
void play_command(void);
void sol_huprou(void);
void sol_finrou(void);
int show_menu(void);
int show_huh(void);
int said_yes(void);
int show_topten(void);
int seed_random(void);
void EXPORT init__sfasol(void);

#define MAXCRED  2000000000L       /* highest amount of STARTPOT             */
#define MAXCHGE  1000000L          /*   and of PROGCHGE                      */
#define MAXTERM  256               /* most channels a host has               */

/*--- the module's data ---------------------------------------------------*/

#ifdef MBBS6                       /* that host has no version in the .MDF   */
char version[]="1.03";
#endif
char mdfname[]="SFASOL.MDF";
struct module solmod={
     "",NULL,sol_sttrou,dfsthn,NULL,NULL,sol_huprou,sol_mcurou,sol_dlarou,
     sol_finrou
};
HMCVFILE solmb=NULL;
DFAFILE *soldat=NULL;
FILE *prgfile=NULL;                /* never used                             */
int realcred=0;
long playtime=0L;
long jackpot=0L;
char *kforce="";
char *modname="Progressive Klondike Solitare";
char *pcterror="SFASOL:  Jackpot percentages exceed 100!";
int regmsgs[]={ACTCOD,0};

char *hostname;
int modstt;
void *sessions;
struct player *ses;
struct player *tmpplr;
long progchge;
long startpot;
int doprog;
int winner[NWINNERS];
int actualcr;
int dedstpot;
int koption;
unsigned char missing[DECKSIZ];
char *resetid[MAXTERM];            /* player to reset, waiting for a "Y"     */
char dfltchr[MAXTERM];             /*   and the default answer               */
char *solitkey;                    /* SOLITKEY: key needed to play           */

void EXPORT                        /* the module's entry point               */
init__sfasol(void)
{
     FILE *fp=NULL;
     int total;
     char line[50];

     hostname=HOSTNAME;
#ifdef MBBS6
     vertxt=version;
     solmb=regcheck("SFASOL",regmsgs,0);
#else
     solmb=regcheck("SFASOL",regmsgs,1);
#endif
     stzcpy(solmod.descrp,gmdnam(mdfname),MNMSIZ);
     modstt=register_module(&solmod);
     register_textvar("SFASOL_MODNAM",txv_name);
     register_textvar("SFASOL_JACKPT",txv_jackpot);
     soldat=dfaOpen("SFASOL.DAT",sizeof(struct player),NULL);
     seed_random();
     doprog=ynopt(DOPROG);
     if (doprog) {
          actualcr=ynopt(ACTUALCR);
          if (ynopt(REALCRED)) {
               realcred=1;
          }
          total=winner[0]=numopt(WINNER01,0,100);
          if ((total+=winner[1]=numopt(WINNER02,0,100)) > 100) {
               catastro(pcterror);
          }
          if ((total+=winner[2]=numopt(WINNER03,0,100)) > 100) {
               catastro(pcterror);
          }
          if ((total+=winner[3]=numopt(WINNER04,0,100)) > 100) {
               catastro(pcterror);
          }
          if ((total+=winner[4]=numopt(WINNER05,0,100)) > 100) {
               catastro(pcterror);
          }
          if ((total+=winner[5]=numopt(WINNER06,0,100)) > 100) {
               catastro(pcterror);
          }
          if ((total+=winner[6]=numopt(WINNER07,0,100)) > 100) {
               catastro(pcterror);
          }
          if ((total+=winner[7]=numopt(WINNER08,0,100)) > 100) {
               catastro(pcterror);
          }
          if ((total+=winner[8]=numopt(WINNER09,0,100)) > 100) {
               catastro(pcterror);
          }
          if ((total+=winner[9]=numopt(WINNER10,0,100)) > 100) {
               catastro(pcterror);
          }
          koption=ynopt(KOPTION);
          kforce=stgopt(KFORCE);
          startpot=lngopt(STARTPOT,0L,MAXCRED);
          progchge=lngopt(PROGCHGE,0L,MAXCHGE);
          dedstpot=ynopt(DEDSTPOT);
          fp=fopen("SFASOL.PRG","rt");
          if (fp != NULL) {
               fscanf(fp,"%s",line);
               jackpot=atol(line);
               fscanf(fp,"%s",line);
               playtime=atol(line);
               fclose(fp);
          }
          else {
               jackpot=startpot;
               playtime=0L;
               save_jackpot();
          }
     }
     solitkey=stgopt(SOLITKEY);
     tmpplr=(struct player *)alczer(sizeof(struct player));
     sessions=alcblok(nterms,sizeof(struct player));
     setmem(resetid,sizeof(resetid),0);
     setmem(dfltchr,sizeof(dfltchr),0);
#ifndef MBBS6
     init_agent();
#endif
     show_product_line(solmod.descrp);
     rtkick(TICK,timer);
}

GBOOL                              /* a line from a user of the module       */
sol_sttrou(void)
{
     char answer;
     int chan;
     char userid[UIDSIZ];

     setmbk(solmb);
     dfaSetBlk(soldat);
     ses=get_session(usrnum);
     switch (usrptr->substt) {
     case 0:                       /* he enters                              */
          if (!haskey(solitkey)) {
               prfmsg(CANTPLAY);
               outprf(usrnum);
               return(0);
          }
          if (regedition > 0 && count_players() >= regedition) {
               prfmsg(PLRLIM);
               return(0);
          }
          setmem(ses,sizeof(struct player),0);
          find_player(0);
          if (!dfaAcqEQ(ses,usaptr->userid,0)) {
               prfmsg(ENT,vertxt);
          }
          else if (ses->cardback < 0 || ses->cardback > LASTBACK) {
               ses->cardback=DEFBACK;
          }
          if (ses->flags&ANSI) {
               prf("\33[2J");
          }
          show_menu();
          break;
     case MENU:
     case MENU1:
     case MENU2:
     case MENUS:
     case MENU1S:
     case MENU2S:
          if (!menu_choice()) {
               rstrxf();
               setmem(ses,sizeof(struct player),0);
               return(0);
          }
          break;
     case YOUWIN:
          record_game(0);
          show_menu();
          break;
     case GRAPHICS:
          choose_graphics();
          break;
     case QUITWARN:
          if (said_yes()) {
               prfmsg(usrptr->substt=KLXQUIT,
                      !doprog || ses->flags&FORPOT ? "Loss Recorded, " : "");
               if (!regdemo) {
                    end_game(1);
               }
          }
          else {
               usrptr->substt=KLONPLAY;
          }
          break;
     case HITRET:
          if (koption) {
               prfmsg(INSTRC,l2as(progchge));
          }
          else {
               prfmsg(INSTRB,l2as(progchge));
          }
          prfmsg(usrptr->substt=RETURN);
          break;
     case KLXSAVE:
     case KLXQUIT:
     case RETURN:
          show_menu();
          break;
     case KLRESTRD:
          prfmsg(usrptr->substt=KLONPLAY);
          if (ses->flags&ANSI) {
               prf("\33[2J");
          }
          show_board();
          break;
     case KLONPLAY:
          if (regdemo && ses->moves >= DEMOLIM) {
               prfmsg(DEMOVR);
               setmem(ses,sizeof(struct player),0);
               return(0);
          }
          play_command();
          break;
     case PROGASK:
          if (margc == 0) {
               break;
          }
          if (sameas(margv[0],"X")) {
               show_menu();
          }
          else if (sameto("N",margv[0])) {
               start_play();
          }
          else if (sameto("Y",margv[0])) {
               if (can_afford(0)) {
                    charge_game();
                    ses->flags|=FORPOT;
                    start_play();
               }
          }
          break;
     case GETUSER:
          bgncnc();
          stzcpy(userid,cncall(),UIDSIZ);
          if (sameas(userid,"x")) {
               break;
          }
          dfaSetBlk(accbb);
          if (dfaQueryEQ(userid,0)) {
               prfmsg(usrptr->substt=RSETUSER,userid);
               strcpy(resetid[usrnum]=alczer(strlen(userid)+1),userid);
               dfltchr[usrnum]=getdft();
               dfaRstBlk();
          }
          else {
               dfaRstBlk();
               prfmsg(NOSUSER);
               show_menu();
          }
          break;
     case RSETUSER:
          chkdft(dfltchr[usrnum]);
          bgncnc();
          answer=cncchr();
          if (answer == 'Y') {
               reset_player(tmpplr,resetid[usrnum]);
               chan=find_user(resetid[usrnum]);
               if (chan != -1) {
                    prfmlt(KLONRSET);
                    outmlt(chan);
                    clrmlt();
               }
               prfmsg(USERRSET,resetid[usrnum]);
          }
          free(resetid[usrnum]);
          resetid[usrnum]=NULL;
          dfltchr[usrnum]='\0';
          show_menu();
          break;
     }
     show_prompt();
     outprf(usrnum);
     clrprf();
     return(1);
}

void
start_play(void)                   /* deal a new game and show it            */
{
     prfmsg(usrptr->substt=KLONPLAY);
     deal_game();
     if (ses->flags&ANSI) {
          prf("\33[2J");
     }
     show_board();
     if (ses->flags&FORPOT) {
          prfmsg(CREDGONE,l2as(progchge));
     }
}

int                                /* returns 0 if he leaves the module      */
menu_choice(void)                  /* a choice from the menu                 */
{
     char c;

     if (ses->flags&ANSI) {
          prf("\33[0;36;40m");
     }
     if (HAS_MASTER() && doprog && sameas(margv[0],"sysop")) {
          prf("%s",jackpot_report());
          return(1);
     }
     c=margv[0][0];
     if (c >= 'a' && c <= 'z') {
          c-='a'-'A';
     }
     switch (c) {
     case 'P':
          ses->flags|=PLAYING;
          if (ses->flags&SAVED) {
               prfmsg(usrptr->substt=KLRESTRD,doprog && ses->flags&FORPOT ?
                      "\r(Note: this game counts towards the jackpot)" : "");
          }
          else if (!doprog) {
               start_play();
          }
          else if (!IS_MASTER() && haskey(kforce)) {
               start_play();
          }
          else if (!koption) {
               if (can_afford(0)) {
                    charge_game();
                    start_play();
               }
          }
          else {
               prfmsg(usrptr->substt=PROGASK,l2as(progchge));
          }
          break;
     case 'T':
          show_topten();
          prfmsg(usrptr->substt=RETURN);
          break;
     case 'S':
          if (!(ses->flags&SYMBOLS)) {
               ses->flags|=SYMBOLS;
          }
          else {
               ses->flags&=~SYMBOLS;
          }
          show_menu();
          break;
     case 'I':
          prfmsg(INSTRA);
          if (!doprog) {
               prfmsg(usrptr->substt=RETURN);
          }
          else {
               prfmsg(usrptr->substt=HITRET);
          }
          break;
     case 'G':
          prfmsg(usrptr->substt=GRAPHICS);
          break;
     case 'X':
          prfmsg(KLEXIT);
          setmem(ses,sizeof(struct player),0);
          return(0);
     case 'R':
          if (HAS_MASTER()) {
               prfmsg(usrptr->substt=GETUSER);
          }
          else {
               show_huh();
          }
          break;
     default:
          show_menu();
     }
     return(1);
}

int
choose_graphics(void)              /* a choice from the graphics menu        */
{
     switch (toupper(margv[0][0])) {
     case '3':
          if (ses->flags&ANSI) {
               prf("\33[0;36;40m");
               prf("\33[2J");
          }
          ses->flags&=~ANSI;
          ses->flags&=~ASCII;
          ses->flags|=SHORT;
          show_menu();
          break;
     case '2':
          ses->flags&=~SHORT;
          ses->flags&=~ASCII;
          ses->flags|=ANSI;
          show_menu();
          break;
     case '1':
          if (ses->flags&ANSI) {
               prf("\33[0;36;40m");
               prf("\33[2J");
          }
          ses->flags&=~SHORT;
          ses->flags&=~ANSI;
          ses->flags|=ASCII;
          show_menu();
          break;
     case 'X':
          show_menu();
          break;
     default:
          prfmsg(VALGRAPH);
     }
     if (dfaAcqEQ(NULL,ses->userid,0)) {
          dfaUpdate(ses);
     }
     return(0);
}

int
show_prompt(void)
{
     if (ses->flags&ANSI && usrptr->substt == KLONPLAY) {
          prf("\33[0;36;40m");
          prf("\33[19H");
     }
     prf(":");
     return(0);
}

int
clear_prompt(void)                 /* empty the lines below the board (ANSI) */
{
     int i;

     for (i=19 ; i <= 25 ; i++) {
          prf("\33[%dH",i);
          prf("\33[K");
     }
     prf("\33[19H");
     return(0);
}

void
play_command(void)                 /* a line typed during a game             */
{
     char from;
     char to;

     if (ses->flags&ANSI) {
          prf("\33[0;36;40m");
     }
     if (margc == 0) {
          if (!(usrptr->flags&INJOIP)) {
               show_huh();
          }
          return;
     }
     if (ses->flags&ANSI) {
          clear_prompt();
     }
     if (margc == 1) {
          if (sameas(margv[0],"?") || sameas(margv[0],"HELP")) {
               if (ses->flags&ANSI) {
                    prf("\33[2J");
               }
               prfmsg(KLHELP);
               return;
          }
          if (sameas(margv[0],"REDRAW") || sameas(margv[0],"RE") ||
              sameas(margv[0],"undo")) {
               if (sameas(margv[0],"UNDO")) {
                    if (!undo_move()) {
                         prfmsg(CANTUNDO);
                         return;
                    }
               }
               if (ses->flags&ANSI) {
                    prf("\33[2J");
               }
               show_board();
               return;
          }
          if (sameas(margv[0],"NORMAL") || sameas(margv[0],"ASCII")) {
               if (ses->flags&ANSI) {
                    prf("\33[0;36;40m");
                    prf("\33[2J");
               }
               ses->flags&=~SHORT;
               ses->flags&=~ANSI;
               ses->flags|=ASCII;
               if (dfaAcqEQ(NULL,ses->userid,0)) {
                    dfaUpdate(ses);
               }
               prfmsg(KLGRN);
               return;
          }
          if (sameas(margv[0],"ANSI") || sameas(margv[0],"COLOR")) {
               ses->flags&=~SHORT;
               ses->flags&=~ASCII;
               ses->flags|=ANSI;
               if (dfaAcqEQ(NULL,ses->userid,0)) {
                    dfaUpdate(ses);
               }
               prf("\33[0;36;40m");
               prf("\33[2J");
               prfmsg(KLGRA);
               return;
          }
          if (sameas(margv[0],"SHORT")) {
               if (ses->flags&ANSI) {
                    prf("\33[0;36;40m");
                    prf("\33[2J");
               }
               ses->flags|=SHORT;
               if (dfaAcqEQ(NULL,ses->userid,0)) {
                    dfaUpdate(ses);
               }
               prfmsg(KLGRS);
               return;
          }
          if (sameas(margv[0],"SYMBOL") || sameas(margv[0],"SYMBOLS")) {
               if (ses->flags&ANSI) {
                    prf("\33[0;36;40m");
                    prf("\33[2J");
               }
               if (!(ses->flags&SYMBOLS)) {
                    ses->flags|=SYMBOLS;
               }
               else {
                    ses->flags&=~SYMBOLS;
               }
               if (dfaAcqEQ(NULL,ses->userid,0)) {
                    dfaUpdate(ses);
               }
               prfmsg(SYGRS);
               return;
          }
          if (sameas(margv[0],"X")) {
               prfmsg(usrptr->substt=KLXSAVE,doprog && ses->flags&FORPOT ?
                      "\r(Note: if not finished, game will be void when "
                      "progressive is awarded)" : "");
               end_game(0);
               return;
          }
          if (sameas(margv[0],"Q")) {
               prfmsg(usrptr->substt=QUITWARN);
               return;
          }
          if (sameas(margv[0],"D")) {
               flip_deck(0);
               return;
          }
     }
     else if (margc == 2) {
          rstrin();
          if (inplen >= 3) {
               from=input[0];
               to=input[2];
               if (move_card(toupper(from),toupper(to),0)) {
                    return;
               }
          }
     }
     show_huh();
}

void
sol_huprou(void)                   /* a user hangs up: keep his game         */
{
     if ((usrptr->state == modstt && usrptr->substt == KLONPLAY) ||
         usrptr->substt == QUITWARN) {
          dfltchr[usrnum]='\0';
          if (resetid[usrnum] != NULL) {
               free(resetid[usrnum]);
               resetid[usrnum]=NULL;
          }
          ses=get_session(usrnum);
          ses->flags|=SAVED;
          dfaSetBlk(soldat);
          if (dfaAcqEQ(NULL,ses->userid,0)) {
               dfaUpdate(ses);
          }
          dfaRstBlk();
     }
}

void
sol_finrou(void)                   /* the host stops                         */
{
     clsmsg(solmb);
     dfaClose(soldat);
}

int
show_menu(void)
{
     char mode[6];
     int menu;

     if (ses->flags&ANSI) {
          prf("\33[0;36;40m");
          strcpy(mode,"ANSI");
          menu=1;
     }
     else if (ses->flags&ASCII) {
          strcpy(mode,"ASCII");
          menu=0;
     }
     else {
          strcpy(mode,"SHORT");
          menu=2;
     }
     prfmsg(usrptr->substt=menu+(HAS_MASTER() ? 3 : 0)+MENU,vertxt,
            ses->flags&SYMBOLS ? "SYMBOLS" : "TEXT   ",mode,
            doprog ? "\rCurrent progressive Jackpot : " : "",
            doprog ? spr("\33[37m%s\33[36m credits!\r",l2as(jackpot)) : "",
            doprog && HAS_MASTER() ?
            "\rType SYSOP for progressive info.\r" : "");
     return(0);
}

int
show_huh(void)
{
     prfmsg(KLONHUH);
     return(0);
}

int
said_yes(void)
{
     switch (toupper(margv[0][0])) {
     case 'Y':
          return(1);
     }
     return(0);
}

int
show_topten(void)
{
     int rank;
     int more;
     struct player rec;

     rank=0;
     setmem(&rec,sizeof(struct player),0);
     if (dfaAcqHI(&rec,1) && rec.wins != 0) {
          prfmsg(TTHEADR,doprog ? "   Stands to Win  " : "");
          prfmsg(TTFOOTR,doprog ? "-=================" : "");
          do {
               rank++;
               if (rec.wins > 0) {
                    prf(" %-29s   %9s   %9s",rec.userid,l2as(rec.wins),
                        l2as(rec.losses));
                    if (doprog && winner[rank-1] > 0) {
                         prf(" %9s credits",l2as(jackpot*winner[rank-1]/100));
                    }
                    prf("\r");
               }
               else {
                    prf(" (No number %d)\r",rank);
               }
               more=dfaQueryPR();
               if (more) {
                    dfaAbsRec(&rec,1);
               }
          } while (rank < NWINNERS && more);
          while (rank < NWINNERS) {
               prf(" (No number %d)\r",++rank);
          }
     }
     else {
          prfmsg(TTNONE1);
          outprf(usrnum);
          return(0);
     }
     prfmsg(TTFOOTR,doprog ? "-=================" : "");
     outprf(usrnum);
     return(0);
}

int
seed_random(void)
{
     srand((INT16)(time(NULL)%32767L));
     return(0);
}
