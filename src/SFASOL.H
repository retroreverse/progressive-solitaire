/***************************************************************************
 *   SFASOL.H                                                              *
 *                                                                         *
 *   Progressive Klondike Solitaire (Soft Arts Ltd.): records, state and   *
 *   the routines of the three units SFASOL.C, SOLGAME.C and SOLAGENT.C.   *
 ***************************************************************************/
#ifndef SFASOL_H
#define SFASOL_H

#include "SFASOLM.H"               /* message and option numbers             */

#define DECKSIZ  52                /* cards in the deck                      */
#define NSUITS   4                 /* suits: spades, hearts, diamonds, clubs */
#define NCOLUMNS 7                 /* columns on the table                   */
#define NSTOCK   24                /* cards that are not dealt to a column   */
#define COLSIZ   18                /* most cards in a column                 */
#define NSHOWN   12                /* most face-up cards in a column         */
#define NWINNERS 10                /* places that share the jackpot          */
#define LASTBACK 12                /* card backs the client has: 0 to this   */
#define DEFBACK  9                 /*   the one a new player gets            */
#define KING     12                /* rank of a king, an ace has 0           */
#define LOSTCARD 53                /* takes the place of a doubled card      */
#define DEMOLIM  15                /* moves in a demo game                   */
#define WON      99                /* move_card(): that was the last one     */
#define TICK     120               /* seconds between two calls of timer()   */

/* A card is a number from 1 to 52, 13 for each suit, 0 = none.              */

struct board {                     /* the cards of a game                    */
     unsigned char ace[NSUITS];    /* +00  cards on each ace pile            */
     unsigned char deckpos;        /* +04  deck cards up to the one showing  */
     unsigned char first[NCOLUMNS];/* +05  first face-up card, from 1        */
     unsigned char deck[NSTOCK];   /* +0C  the deck                          */
     unsigned char column[NCOLUMNS][COLSIZ]; /* +24                          */
};

struct player {                    /* a player's record in SFASOL.DAT        */
     INT16 wins;                   /* +000 games won, also a key             */
     INT16 losses;                 /* +002 games lost                        */
     char userid[UIDSIZ];          /* +004 key of the record                 */
     INT16 flags;                  /* +022 the flags below                   */
     long faceclr;                 /* +024 three colors of the client        */
     long textclr;                 /* +028                                   */
     long tableclr;                /* +02C                                   */
     INT16 cardback;               /* +030 back of the cards (client)        */
     struct board now;             /* +032 the game                          */
     struct board undo;            /* +0D4   and how it was before the move  */
     unsigned char moves;          /* +176 moves in this game                */
     char spare[108];              /* +177                                   */
};

#define ASCII    0x0001            /* draws with letters, 80 columns         */
#define ANSI     0x0002            /* draws in color                         */
#define SHORT    0x0004            /* draws a short board                    */
#define SYMBOLS  0x0008            /* the suits as IBM symbols               */
#define CANUNDO  0x0010            /* there is a move to undo                */
#define FORPOT   0x0020            /* this game counts for the jackpot       */
#define SAVED    0x0040            /* has a game to go on with               */
#define DEALT    0x0080            /* the client has a game on its table     */
#define PLAYING  0x0100            /* takes one of the places in the game    */
#define CLIOPT   0x0200            /* an option of the client, kept here     */

/* conditions, as every unit of the module spells them */
#define IS_MASTER()    ((usrptr->flags&MASTER) ? 1 : 0)
#define HAS_MASTER()   ((char)((usrptr->flags&MASTER) ? 1 : 0))

/* SFASOL.C: the module's data */
extern char mdfname[];
extern struct module solmod;
extern HMCVFILE solmb;             /* the message file                       */
extern DFAFILE *soldat;            /* the players' records                   */
extern int realcred;               /* REALCRED: prizes are paid credits      */
extern long playtime;              /* minutes played this month, halved      */
extern long jackpot;               /* the progressive jackpot                */
extern char *kforce;               /* KFORCE: key that makes play free       */
extern char *modname;              /* the name of the game                   */
extern int modstt;                 /* the module's number                    */
extern void *sessions;             /* the records of all channels            */
extern struct player *ses;         /* record of the present user             */
extern struct player *tmpplr;      /*   and of another player                */
extern long progchge;              /* PROGCHGE: price of a game              */
extern long startpot;              /* STARTPOT: what a new jackpot has       */
extern int doprog;                 /* DOPROG: there is a jackpot             */
extern int winner[];               /* WINNER01-10: percent for each place    */
extern int actualcr;               /* ACTUALCR: post the prizes              */
extern int dedstpot;               /* DEDSTPOT: count STARTPOT as a cost     */
extern int koption;                /* KOPTION: a game may be free            */
extern unsigned char missing[];    /* fix_board(): 1 = not seen yet          */

/* SOLGAME.C: the game */
extern int show_aces(void);
extern int card_suit(unsigned char card);
extern int remove_deck_card(void);
extern int can_afford(int quiet);
extern void charge_game(void);
extern struct player *get_session(int chan);
extern int find_player(int client);
extern void reset_player(struct player *p,char *userid);
extern int deal_game(void);
extern int undo_move(void);
extern int end_game(int lost);
extern int record_game(int lost);
extern int flip_deck(int client);
extern int save_undo(void);
extern unsigned char suit_letter(unsigned char card);
extern unsigned char suit_char(unsigned char c);
extern unsigned char face_char(unsigned char card);
extern int put_card(unsigned char column,unsigned char card);
extern void sol_dlarou(char *userid);
extern void sol_mcurou(void);
extern char *jackpot_report(void);
extern int fits_on(unsigned char card,unsigned char other);
extern int bottom_card(unsigned char column);
extern int move_stack(int from,int to,int client);
extern int fix_board(void);
extern int card_rank(unsigned char card);
extern int move_cards(int from,int to,int pos,int client);
extern int drop_card(int column,int client);
extern int move_to_ace(int from,int client);
extern int move_from_deck(int to,int client);
extern int check_win(int client);
extern int move_card(int from,int to,int client);
extern int lost_card(void);
extern int show_deck(void);
extern int show_color(unsigned char card);
extern int show_board(void);
extern int show_column(unsigned char column);
extern int erase_cards(int column,int count);
extern char *replace_char(char *text,char from,char to);
extern void show_message(int msg);
extern int count_players(void);
extern void timer(void);
extern void save_jackpot(void);
extern void send_output(void);
extern char *txv_name(void);
extern char *txv_jackpot(void);

/* SOLAGENT.C: the client program */
#ifndef MBBS6
extern void init_agent(void);
#endif

#endif
