/********************************* MAN.C ************************************
*  (C) Copyright 1987-1993  Computer System Architects, Provo UT.           *
*  This Mandelbrot program is the property of Computer System Architects    *
*  (CSA) and is provided only as an example of a transputer/PC program for  *
*  use  with CSA's Transputer Education Kit and other transputer products.  *
*  You may freely distribute copies or modifiy the program as a whole or in *
*  part, provided you insert in each copy appropriate copyright notices and *
*  disclaimer of warranty and send to CSA a copy of any modifications which *
*  you plan to distribute.                                                  *
*  This program is provided as is without warranty of any kind. CSA is not  *
*  responsible for any damages arising out of the use of this program.      *
*                                                                           *
*  Portions and updates Copyright (C) 1991 Parham Data Products.            *
*  All rights reserved.                                                     *
*  Mandelbrot Renderer v2.2 for Parham Data Products 8401 Transputer board  *
*  and other B004 compatibles.                                              *
****************************************************************************/
/****************************************************************************
* This program man.c is the main part of mandelbrot. It includes setting up *
* the VGA/CGA screen and user options. It calls appropiate driver functions *
* to reset and send data to and from network of transputers.                *
****************************************************************************/


#include <dos.h>
#include <stdio.h>
#include <stdlib.h>
#include <conio.h>
#include <alloc.h>
#include <mem.h>
#include <time.h>
#include <math.h>
#include "lkio.h"


#define TRUE  1
#define FALSE 0

#define LINK_BASE 0x150
#define DMA_CHAN  1

#define JOBCOM 0L
#define PRBCOM 1L
#define DATCOM 2L
#define RSLCOM 3L
#define FLHCOM 4L

#define CTRL_C 0x03
#define F1     0x13b
#define F2     0x13c
#define F3     0x13d
#define F4     0x13e
#define F5     0x13f
#define F6     0x140
#define F7     0x141
#define F8     0x142
#define LARW   0x14b
#define RARW   0x14d
#define UARW   0x148
#define DARW   0x150
#define PGUP   0x149
#define PGDN   0x151
#define HOME   0x147
#define END    0x14f
#define INS    0x152
#define DEL    0x153
#define ESC    0x1b
#define ENTR   0x0d

#define INSM    0x200
#define MAXPIX  64
#define BUFSIZE 20
#define REAL    double
#define loop    for (;;)

#define AUTOFILE "man.dat"
#define PAUSE    3

#define MIN_BLACK_PCT 20
#define MAX_BLACK_PCT 70

#define HIR  2.5
#define LOR  3.0e-14
#define f(x) sqrt(log(x)-log(LOR)+1.0)

typedef unsigned int uint;

void com_loop(int);
void auto_loop(void);
void auto_explore(void);
int render_frame(void);
void scan_tran(void);
void scan_host(void);
int iterate(REAL,REAL,int);
int calc_iter(double);
void init_window(void);
void save_coord(void);
void zoom(int *);
void apply_zoom_box(int,int,int,int);
int zoom_too_deep(void);
void eval_auto_box(int,int,int,int,int *,int *,int *);
int pick_auto_region(int *,int *,int *,int *,int);
void region(int *,int *,int *,int *,int *);
int counts(void);
int get_key(void);
void flush_keys(void);
void waitsec(int);
int ctrl_c_handler(void);
void restore_hardware(void);
void quit_program(int);
void init_fbuf(void);
void free_fbuf(void);
void clear_fbuf(void);
void swap_fbuf(void);
void vram_to_fbuf(void);
int fb_get_color(int,int);
int fb_hrc_bit(int,int);
void fb_ega_vect(int,int,int,char *);
void fb_cga_vect(int,int,int,char *);
void fb_hrc_vect(int,int,int,char *);
void draw_box(int,int,int,int);
void ibm_mode(int);
void hrc_graph_mode(void);
void hrc_text_mode(void);
void ega_init_pal(void);
void ega_set_pal(int,int);
void cga_set_pal(int,int);
void h_line(int,int,int,int);
void v_line(int,int,int,int);
void clear_scr(void);
void ega_rect(uint,uint,uint,uint,uint);
void cga_rect(uint,uint,uint,uint,uint);
void hrc_rect(uint,uint,uint,uint,uint);
void boot_mandel(void);
int load_buf(char *,int);
extern void hrc_vect();
extern void cga_vect();
extern void ega_vect();
extern void vga_vect();
/*
extern scan_tran(),scan_host();
*/


static int autz;
static int host;
static int net_fxp;
static int hicnt = 1024;
static int locnt = 150;
static int mxcnt;
static int lb = LINK_BASE;
static int dc = 0;
static int ps = PAUSE;
static int color = -1;
static int screen_w;
static int screen_h;
static int lkio_ready = FALSE;
static int in_tran_io = FALSE;
static int dma_active = FALSE;
static int in_graphics = FALSE;
static int has_image = FALSE;
static int in_auto_explore = FALSE;
static int queued_auto = FALSE;
static int render_aborted = FALSE;
static int fb_planes = 0;
static uint fb_plane_size = 0;
static unsigned char far *fb_plane[4];
static void (*scan)(void) = scan_host;
static void (*data_in)(char *,uint) = chan_in;
static void (*rect)(uint,uint,uint,uint,uint);
static void (*scr_vect)(int,int,int,char *);
static void (*fb_vect)(int,int,int,char *);
static void (*vect)(int,int,int,char *);
static FILE *fpauto;

static union REGS regs;
static unsigned lt;
static int D[2][2] = {
   {0,2},
   {3,1}
};


int main(argc,argv)
int argc;
char *argv[];
{
   int i,ch,start_key = 0,aok = 1;
   char *s;

   ctrlbrk(ctrl_c_handler);
   srand((unsigned)time(NULL));

   printf("Mandelbrot Renderer v2.2 for Parham Data Products 8401 Transputer board\nand other B004 compatibles.\n\n");
   printf("Original work Copyright (C) 1988 Computer System Architects.\nAll rights reserved.\n");
   printf("Portions and updates Copyright (C) 1991 Parham Data Products.\nAll rights reserved.\n\n");

   for (i = 1; i < argc && argv[i][0] == '-'; i++) {
      for (s = argv[i]+1; *s != '\0'; s++) {
         switch (*s) {
            case 'a':
               if (sscanf(s+1,"%d",&ps) == 1) s++;
               if ((ps < 0) || (ps > 9)) ps = PAUSE;
               autz = 1;
               break;

            case 'b':
               if (i >= argc) {
                  aok = 0;
                  break;
               }
               aok &= sscanf(argv[++i],"%i",&lb) == 1 && *(s+1) == '\0';
               break;

            case 'c':
               color = 1;
               break;

            case 'd':
               aok &= sscanf(s+1,"%d",&dc) == 1;
               if (aok) s++;
               aok &= (dc >= 1) && (dc <= 3);
               break;

            case 'e':
               color = 2;
               break;

            case 'h':
               color = 0;
               break;

            case 'i':
               if (i >= argc) {
                  aok = 0;
                  break;
               }
               aok &= sscanf(argv[++i],"%i",&mxcnt) == 1 && *(s+1) == '\0';
               break;

            case 'p':
               data_in = dma_in;
               dc = DMA_CHAN;
               break;

            case 't':
               host = 1;
               break;

            case 'v':
               color = 3;
               break;

            default:
               aok = 0;
               break;
         }
      }
   }

   aok &= i == argc;
   if (!aok) {
      printf("Usage: man [-b #] [-i #] [-a[#]cd#ehptv]\n");
      printf("  -a  auto-zoom, coord. from file 'man.dat', # sec. pause\n");
      printf("  -b  link adaptor base address, # is base (default 0x150)\n");
      printf("  -c  use cga graphics\n");
      printf("  -e  use ega graphics\n");
      printf("  -d  DMA channel, # can be 1-3 (default 1)\n");
      printf("  -h  use hercules graphics\n");
      printf("  -i  max. iteration count, # is iter. (default variable)\n");
      printf("  -p  use program I/O, no DMA (default use DMA)\n");
      printf("  -t  use host, no transputers (default transputers)\n");
      printf("  -v  use vga graphics\n");
      quit_program(1);
   }

   if (color == -1) {
      printf("h)ercules c)ga e)ga v)ga: ");
      ch = getchar();
      if (ch == EOF || ch == CTRL_C) quit_program(0);
      switch (ch) {
         case 'h':
         case 'H': color = 0; break;
         case 'E':
         case 'e': color = 2; break;
         case 'V':
         case 'v': color = 3; break;
         default:  color = 1; break;
      }
   }

   if (!host) {
      init_lkio(lb,dc,dc);
      lkio_ready = TRUE;
      boot_mandel();
      scan = scan_tran;
   }

   if (color == 0) {
      rect = hrc_rect;
      scr_vect = hrc_vect;
      fb_vect = fb_hrc_vect;
      screen_w = 720; screen_h = 348;
   } else if (color == 1) {
      rect = cga_rect;
      scr_vect = cga_vect;
      fb_vect = fb_cga_vect;
      screen_w = 320; screen_h = 200;
   } else if (color == 2) {
      rect = ega_rect;
      scr_vect = ega_vect;
      fb_vect = fb_ega_vect;
      screen_w = 640; screen_h = 350;
   } else if (color == 3) {
      rect = ega_rect;
      scr_vect = vga_vect;
      fb_vect = fb_ega_vect;
      screen_w = 640; screen_h = 480;
   }
   vect = scr_vect;

   if (autz) {
      if ((fpauto = fopen(AUTOFILE,"r")) == NULL) {
         printf(" -- can't open file: %s\n",AUTOFILE);
         quit_program(1);
      }
   } else {
      printf("\nAfter frame is displayed:\n\n");
      printf("Home - display zoom box, use arrow keys to move & size, ");
      printf("Home again to zoom\n");
      printf("Ins  - toggle between size and move zoom box\n");
      printf("PgUp - reset to outermost frame\n");
      printf("PgDn - save coord. and iter. to file 'man.dat'\n");
      printf("A    - auto-explore random zoom regions (Esc to stop)\n");
      printf("End  - quit (or Ctrl-C at any time)\n");
      printf("\n -- Press a key to continue --\n");
      start_key = get_key();
      if (start_key == END) quit_program(0);
   }

   if (color == 0) {
      hrc_graph_mode();
   } else if (color == 1) {
      ibm_mode(4);
      cga_set_pal(1,1);
   } else if (color == 2) {
      ibm_mode(16);
      ega_init_pal();
   } else if (color == 3) {
      ibm_mode(18);
      ega_init_pal();
   }
   in_graphics = TRUE;
   init_fbuf();

   clear_scr();
   init_window();

   if (dc) {
      dma_on();
      dma_active = TRUE;
   }
   if (autz) auto_loop(); else com_loop(start_key);

   quit_program(0);
   return(0);
}


#define ASPECT_R  0.75
#define MIN_SPAN  2.5
#define CENTER_R -0.75
#define CENTER_I  0.0


int esw,esh;
double center_r,center_i;
double prop_fac,scale_fac;


void com_loop(init_key)
int init_key;
{
   int esc,k;
   double prev_cr,prev_ci,prev_sf;

   esc = FALSE;
   if (init_key == 'a' || init_key == 'A') {
      queued_auto = TRUE;
      init_key = 0;
   }
   prev_cr = center_r;
   prev_ci = center_i;
   prev_sf = scale_fac;

   loop {
      if (!esc) {
         if (!render_frame()) {
            center_r = prev_cr;
            center_i = prev_ci;
            scale_fac = prev_sf;
            vram_to_fbuf();
         }
         if (render_aborted) {
            init_key = 0;
            queued_auto = FALSE;
         }
      }
      flush_keys();
      prev_cr = center_r;
      prev_ci = center_i;
      prev_sf = scale_fac;

      if (queued_auto) {
         queued_auto = FALSE;
         auto_explore();
         esc = TRUE;
      } else if (init_key != 0) {
         k = init_key;
         init_key = 0;
         switch (k) {
            case HOME:
               zoom(&esc);
               continue;
            case PGDN:
               save_coord();
               esc = TRUE;
               break;
            case 'a':
            case 'A':
               auto_explore();
               esc = TRUE;
               break;
            case END:
               return;
            default:
               break;
         }
      }

      switch (get_key()) {
         case HOME:
            zoom(&esc);
            break;
         case PGUP:
            init_window();
            esc = FALSE;
            break;
         case PGDN:
            save_coord();
            esc = TRUE;
            break;
         case 'a':
         case 'A':
            auto_explore();
            esc = TRUE;
            break;
         case END:
            return;
         default:
            esc = TRUE;
            break;
      }
   }
}


void auto_loop(void)
{
   int res;
   double rng;

   loop {
      res = fscanf(fpauto," x:%lf y:%lf range:%lf iter:%d",
         &center_r,&center_i,&rng,&mxcnt);
      if (res == EOF) {
         rewind(fpauto);
         continue;
      }
      if (res != 4) return;
      scale_fac = rng/(esw-1);
      if (!render_frame() || kbhit()) break;
      waitsec(ps);
      if (kbhit()) break;
   }
   flush_keys();
}


void auto_explore(void)
{
   int bx,by,lx,ly,k,has_box,just_reset;
   double prev_cr,prev_ci,prev_sf;

   in_auto_explore = TRUE;
   just_reset = FALSE;
   loop {
      while (kbhit()) {
         k = get_key();
         if (k == ESC) {
            in_auto_explore = FALSE;
            return;
         }
         if (k == END) quit_program(0);
      }

      prev_cr = center_r;
      prev_ci = center_i;
      prev_sf = scale_fac;
      has_box = FALSE;

      if (!pick_auto_region(&bx,&by,&lx,&ly,!just_reset)) {
         init_window();
         just_reset = TRUE;
      } else {
         apply_zoom_box(bx,by,lx,ly);
         if (zoom_too_deep()) {
            init_window();
            just_reset = TRUE;
         } else {
            draw_box(bx,by,lx,ly);
            has_box = TRUE;
            just_reset = FALSE;
         }
      }

      if (!render_frame()) {
         if (has_box) draw_box(bx,by,lx,ly);
         center_r = prev_cr;
         center_i = prev_ci;
         scale_fac = prev_sf;
         vram_to_fbuf();
         in_auto_explore = FALSE;
         return;
      }
   }
}


int render_frame(void)
{
   render_aborted = FALSE;
   if (!has_image) {
      vect = scr_vect;
      (*scan)();
      vram_to_fbuf();
      has_image = TRUE;
      return(TRUE);
   }
   clear_fbuf();
   vect = fb_vect;
   (*scan)();
   if (render_aborted) return(FALSE);
   swap_fbuf();
   return(TRUE);
}


void scan_tran(void)
{
   register int len;
   int k;
   double xrange,yrange;
   struct {
      long com;
      long width;
      long height;
      long maxcnt;
      double lo_r;
      double lo_i;
      double gapx;
      double gapy;
   } prob_st;

   long buf[BUFSIZE];

   xrange = scale_fac*(esw-1);
   yrange = scale_fac*(esh-1);
   prob_st.com = PRBCOM;
   prob_st.width = screen_w;
   prob_st.height = screen_h;
   prob_st.maxcnt = calc_iter(xrange);
   prob_st.lo_r = center_r - (xrange/2.0);
   prob_st.lo_i = center_i - (yrange/2.0);
   prob_st.gapx = xrange / (screen_w-1);
   prob_st.gapy = yrange / (screen_h-1);

   in_tran_io = TRUE;
   word_out(12L*4);
   chan_out((char *)&prob_st,12*4);

   loop {
      if (kbhit()) {
         k = get_key();
         if (k == END) quit_program(0);
         if (k == ESC) render_aborted = TRUE;
         if (k == 'a' || k == 'A') queued_auto = TRUE;
      }
      len = (int)word_in();
      (*data_in)((char *)buf,len);
      if (len == 4) break;
      if (!render_aborted) {
         (*vect)((int)buf[1],(int)buf[2],len-3*4,(char *)&buf[3]);
      }
   }
   in_tran_io = FALSE;
}


void scan_host(void)
{
   register int i,pixvec;
   int x,y,k,maxcnt,multiple;
   double xrange,yrange;
   double lo_r;
   double lo_i;
   double gapx;
   double gapy;
   REAL cx,cy;
   unsigned char buf[MAXPIX];

   xrange = scale_fac*(esw-1);
   yrange = scale_fac*(esh-1);
   maxcnt = calc_iter(xrange);
   lo_r = center_r - (xrange/2.0);
   lo_i = center_i - (yrange/2.0);
   gapx = xrange / (screen_w-1);
   gapy = yrange / (screen_h-1);

   multiple = screen_w/MAXPIX*MAXPIX;
   for (y = 0; y < screen_h; y++) {
      cy = y*gapy+lo_i;
      for (x = 0; x < screen_w; x+=MAXPIX) {
         pixvec = (x < multiple) ? MAXPIX : screen_w-multiple;
         for (i = 0; i < pixvec; i++) {
            cx = (x+i)*gapx+lo_r;
            buf[i] = (unsigned char)iterate(cx,cy,maxcnt);
         }
         (*vect)(x,y,pixvec,(char *)buf);
         if (kbhit()) {
            k = get_key();
            if (k == END) quit_program(0);
            if (k == ESC) {
               render_aborted = TRUE;
               return;
            }
            if (k == 'a' || k == 'A') queued_auto = TRUE;
         }
      }
   }
}


int iterate(cx,cy,maxcnt)
REAL cx,cy;
int maxcnt;
{
   int cnt;
   REAL zx,zy,zx2,zy2,tmp,four;

   four = 4.0;
   zx = zy = zx2 = zy2 = 0.0;
   cnt = 0;
   do {
      tmp = zx2-zy2+cx;
      zy = zx*zy*2.0+cy;
      zx = tmp;
      zx2 = zx*zx;
      zy2 = zy*zy;
      cnt++;
   } while (cnt < maxcnt && zx2+zy2 < four);
   if (cnt != maxcnt) return(cnt);
   return(0);
}


int calc_iter(r)
double r;
{
   if (mxcnt) return(mxcnt);
   if (r <= LOR) return(hicnt);
   return((int)((hicnt-locnt)/(f(LOR)-f(HIR))*(f(r)-f(HIR))+locnt+0.5));
}


void init_window(void)
{
   prop_fac = (ASPECT_R/((double)screen_h/(double)screen_w));
   esw = screen_w;
   esh = (int)(screen_h*prop_fac);
   if (esh <= esw) scale_fac = MIN_SPAN/(esh-1);
   else scale_fac = MIN_SPAN/(esw-1);
   center_r = CENTER_R;
   center_i = CENTER_I;
}


void save_coord(void)
{
   double xrange;

   if (!autz) {
      if ((fpauto = fopen(AUTOFILE,"a")) == NULL) return;
      autz = TRUE;
   }
   xrange = scale_fac*(esw-1);
   fprintf(fpauto,"x:%17.14f y:%17.14f range:%e iter:%d\n",
      center_r,center_i,xrange,calc_iter(xrange));
}


void zoom(esc)
int *esc;
{
   int bx,by,lx,ly;

   region(&bx,&by,&lx,&ly,esc);
   if (*esc) return;
   apply_zoom_box(bx,by,lx,ly);
   if (zoom_too_deep()) init_window();
}


void apply_zoom_box(bx,by,lx,ly)
int bx,by,lx,ly;
{
   double dby,dly,sw,sh,xfac,yfac;

   dby = (double)by * prop_fac;
   dly = (double)ly * prop_fac;
   sw = (double)((bx < lx) ? (lx-bx) : (bx-lx));
   sh = (dby < dly) ? (dly-dby) : (dby-dly);
   center_r += (((double)(bx+lx) - (double)(esw-1))/2.0)*scale_fac;
   center_i += (((dby+dly) - (double)(esh-1))/2.0)*scale_fac;
   xfac = sw / (double)(esw-1);
   yfac = sh / (double)(esh-1);
   scale_fac *= (xfac > yfac) ? xfac : yfac;
}


int zoom_too_deep(void)
{
   double xrange,yrange,gapx,gapy;
   volatile double r1,r2,i1,i2;

   xrange = scale_fac*(esw-1);
   yrange = scale_fac*(esh-1);
   gapx = xrange / (screen_w-1);
   gapy = yrange / (screen_h-1);

   if (!host && net_fxp) {
      if (gapx < 7.5e-9 || gapy < 7.5e-9) return(TRUE);
      return(FALSE);
   }

   if (xrange <= LOR || yrange <= LOR) return(TRUE);
   r1 = center_r;
   r2 = center_r + gapx*0.5;
   i1 = center_i;
   i2 = center_i + gapy*0.5;
   if (r1 == r2 || i1 == i2) return(TRUE);
   return(FALSE);
}


void eval_auto_box(tx,ty,boxw,boxh,black_pct,distinct,changes)
int tx,ty,boxw,boxh;
int *black_pct,*distinct,*changes;
{
   int gx,gy,sx,sy,c,prev_c;
   int blk_cnt,dist_cnt,chg_cnt;
   int prev_row[10];
   uint color_mask,bit;

   blk_cnt = 0;
   dist_cnt = 0;
   chg_cnt = 0;
   color_mask = 0;

   for (gy = 0; gy < 10; gy++) {
      sy = ty + (gy*(boxh-1))/9;
      prev_c = -1;
      for (gx = 0; gx < 10; gx++) {
         sx = tx + (gx*(boxw-1))/9;
         c = fb_get_color(sx,sy);
         if (c == 0) blk_cnt++;
         bit = (uint)(1U << (c & 15));
         if (!(color_mask & bit)) {
            color_mask |= bit;
            dist_cnt++;
         }
         if (prev_c >= 0 && c != prev_c) chg_cnt++;
         if (gy > 0 && c != prev_row[gx]) chg_cnt++;
         prev_c = c;
         prev_row[gx] = c;
      }
   }

   *black_pct = blk_cnt;
   *distinct = dist_cnt;
   *changes = chg_cnt;
}


int pick_auto_region(bx,by,lx,ly,strict_guard)
int *bx,*by,*lx,*ly;
int strict_guard;
{
   int boxw,boxh,max_x,max_y,min_colors,floor_colors,min_changes;
   int tries,tx,ty,black_pct,distinct,changes;
   int score,best_score,best_x,best_y,rich_hits;
   int relax_score,relax_x,relax_y;
   int step_x,step_y,nx,ny,ix,iy,start_ix,start_iy,gx,gy;

   boxw = screen_w/10;
   boxh = screen_h/10;
   max_x = screen_w - boxw;
   max_y = screen_h - boxh;
   min_colors = (color >= 2) ? 6 : 3;
   floor_colors = (color >= 2) ? 4 : 2;
   min_changes = (color >= 2) ? 24 : 14;

   best_score = 0;
   best_x = max_x/2;
   best_y = max_y/2;
   relax_score = 0;
   relax_x = best_x;
   relax_y = best_y;
   rich_hits = 0;

   for (tries = 0; tries < 160; tries++) {
      tx = rand() % (max_x+1);
      ty = rand() % (max_y+1);
      eval_auto_box(tx,ty,boxw,boxh,&black_pct,&distinct,&changes);

      if (black_pct < MIN_BLACK_PCT || black_pct > MAX_BLACK_PCT) continue;
      if (distinct < floor_colors) continue;

      score = distinct*100 + changes*5 + 1;
      if (score > best_score) {
         best_score = score;
         best_x = tx;
         best_y = ty;
      }
      if (distinct >= min_colors && changes >= min_changes) {
         rich_hits++;
         if (rich_hits >= 4) break;
      }
   }

   if (rich_hits == 0) {
      step_x = boxw/4;
      step_y = boxh/4;
      if (step_x < 4) step_x = 4;
      if (step_y < 4) step_y = 4;
      nx = max_x/step_x + 1;
      ny = max_y/step_y + 1;
      start_ix = rand() % nx;
      start_iy = rand() % ny;

      for (iy = 0; iy < ny && rich_hits < 4; iy++) {
         gy = (start_iy + iy) % ny;
         ty = gy * step_y;
         if (ty > max_y) ty = max_y;
         for (ix = 0; ix < nx; ix++) {
            gx = (start_ix + ix) % nx;
            tx = gx * step_x;
            if (tx > max_x) tx = max_x;
            eval_auto_box(tx,ty,boxw,boxh,&black_pct,&distinct,&changes);

            score = distinct*100 + changes*5 + 1;
            if (!strict_guard && black_pct < 100 && score > relax_score) {
               relax_score = score;
               relax_x = tx;
               relax_y = ty;
            }

            if (black_pct < MIN_BLACK_PCT || black_pct > MAX_BLACK_PCT) continue;
            if (distinct < floor_colors) continue;

            if (score > best_score) {
               best_score = score;
               best_x = tx;
               best_y = ty;
            }
            if (distinct >= min_colors && changes >= min_changes) {
               rich_hits++;
               if (rich_hits >= 4) break;
            }
         }
      }
   }

   if (best_score == 0) {
      if (!strict_guard && relax_score > 0) {
         best_x = relax_x;
         best_y = relax_y;
      } else {
         return(FALSE);
      }
   }

   *bx = best_x;
   *by = best_y;
   *lx = best_x + (boxw-1);
   *ly = best_y + (boxh-1);
   return(TRUE);
}


void region(bx,by,lx,ly,esc)
int *bx,*by,*lx,*ly,*esc;
{
   int c,tmp,dx,dy,jmp,boxw,boxh,insert;

   insert = 0;
   jmp = 1;
   boxw = screen_w/10;
   boxh = screen_h/10;
   *esc = FALSE;
   *bx = ((screen_w - boxw)/2);
   *by = ((screen_h - boxh)/2);
   *lx = *bx + (boxw-1);
   *ly = *by + (boxh-1);
   draw_box(*bx,*by,*lx,*ly);
   do {
      c = get_key()+insert;
      if (counts() < 5) jmp++; else jmp = 1;
      draw_box(*bx,*by,*lx,*ly);
      switch (c) {
         case LARW:
            tmp = (*bx >= jmp) ? jmp : *bx;
            *bx -= tmp; *lx -= tmp;
            break;
         case RARW:
            tmp = (*lx+jmp < screen_w) ? jmp : (screen_w-1) - *lx;
            *bx += tmp; *lx += tmp;
            break;
         case UARW:
            tmp = (*ly+jmp < screen_h) ? jmp : (screen_h-1) - *ly;
            *by += tmp; *ly += tmp;
            break;
         case DARW:
            tmp = (*by >= jmp) ? jmp : *by;
            *by -= tmp; *ly -= tmp;
            break;
         case LARW+INSM:
         case DARW+INSM:
            tmp = *lx-*bx;
            dx = (tmp > jmp) ? tmp-jmp : 1;
            dy = (int)((double)screen_h / (double)screen_w * (double)dx);
            *bx += (tmp>>1)-(dx>>1); *lx = *bx+dx;
            *by += ((*ly-*by)>>1)-(dy>>1); *ly = *by+dy;
            break;
         case RARW+INSM:
         case UARW+INSM:
            tmp = *lx-*bx;
            dx = (tmp+jmp < screen_w) ? tmp+jmp : screen_w-1;
            dy = (int)((double)screen_h / (double)screen_w * (double)dx);
            *bx += (tmp>>1)-(dx>>1); *lx = *bx+dx;
            *by += ((*ly-*by)>>1)-(dy>>1); *ly = *by+dy;
            if (*bx < 0) {
               *lx -= *bx; *bx = 0;
            } else if (*lx >= screen_w) {
               *bx -= *lx-(screen_w-1); *lx = screen_w-1;
            }
            if (*by < 0) {
               *ly -= *by; *by = 0;
            } else if (*ly >= screen_h) {
               *by -= *ly-(screen_h-1); *ly = screen_h-1;
            }
            break;
         case INS:
         case INS+INSM:
            insert ^= INSM;
            break;
         case ESC:
         case ESC+INSM:
            *esc = TRUE;
            break;
      }
      draw_box(*bx,*by,*lx,*ly);
   } while ((c & (INSM-1)) != HOME && !*esc);
   draw_box(*bx,*by,*lx,*ly);
}


int counts(void)
{
   unsigned cnts;

   regs.x.ax = 0;
   int86(0x1A,&regs,&regs);
   cnts = regs.x.dx - lt;
   lt = regs.x.dx;
   return(cnts);
}


int get_key(void)
{
   int c;

   c = getch();
   if (c != 0) {
      if (c == CTRL_C) quit_program(0);
      return(c);
   }
   return(0x100 + getch());
}


void flush_keys(void)
{
   while (kbhit()) {
      (void)get_key();
   }
}


void waitsec(s)
int s;
{
   long start,now;

   time(&start);
   do {
      if (kbhit()) break;
      time(&now);
   } while ((now-start) < s);
}


int ctrl_c_handler(void)
{
   restore_hardware();
   return(0);
}


void restore_hardware(void)
{
   if (dma_active) {
      dma_off();
      dma_active = FALSE;
   }
   if (in_tran_io && lkio_ready) {
      rst_adpt(TRUE);
      in_tran_io = FALSE;
   }
   if (in_graphics) {
      ibm_mode(3);
      if (color == 0) hrc_text_mode();
      in_graphics = FALSE;
   }
}


void quit_program(code)
int code;
{
   restore_hardware();
   if (fpauto != NULL) {
      fclose(fpauto);
      fpauto = NULL;
   }
   free_fbuf();
   exit(code);
}


#define MAXROWS 350
#define MAXCOLS 640
#define COLBYTES MAXCOLS/8
#define GRAFOUT(index,value) {outp(0x3Ce,index); outp(0x3Cf,value);}
#define SEQOUT(index,value)  {outp(0x3C4,index); outp(0x3C5,value);}


void init_fbuf(void)
{
   int p;

   if (color == 0) {
      fb_planes = 1;
      fb_plane_size = 0x8000U;
   } else if (color == 1) {
      fb_planes = 1;
      fb_plane_size = 0x4000U;
   } else {
      fb_planes = 4;
      fb_plane_size = (uint)screen_h * 80U;
   }

   for (p = 0; p < fb_planes; p++) {
      fb_plane[p] = (unsigned char far *)farmalloc((unsigned long)fb_plane_size);
      if (fb_plane[p] == NULL ||
         FP_SEG(fb_plane[p]) + ((fb_plane_size + 31U) >> 4) > 0xa000U) {
         restore_hardware();
         printf(" -- insufficient memory for frame buffer\n");
         quit_program(1);
      }
      _fmemset(fb_plane[p],0,fb_plane_size);
   }
}


void free_fbuf(void)
{
   int p;

   for (p = 0; p < fb_planes; p++) {
      if (fb_plane[p] != NULL) {
         farfree(fb_plane[p]);
         fb_plane[p] = NULL;
      }
   }
   fb_planes = 0;
}


void clear_fbuf(void)
{
   int p;

   for (p = 0; p < fb_planes; p++) {
      _fmemset(fb_plane[p],0,fb_plane_size);
   }
}


void swap_fbuf(void)
{
   int p;

   if (color == 0) {
      _fmemcpy((void far *)0xb0000000L,fb_plane[0],fb_plane_size);
   } else if (color == 1) {
      _fmemcpy((void far *)0xb8000000L,fb_plane[0],fb_plane_size);
   } else {
      GRAFOUT(0,0);
      GRAFOUT(1,0);
      GRAFOUT(3,0);
      GRAFOUT(5,0);
      GRAFOUT(8,0xff);
      for (p = 0; p < 4; p++) {
         SEQOUT(2,1 << p);
         _fmemcpy((void far *)0xa0000000L,fb_plane[p],fb_plane_size);
      }
      SEQOUT(2,0x0f);
   }
}


void vram_to_fbuf(void)
{
   int p;

   if (color == 0) {
      _fmemcpy(fb_plane[0],(void far *)0xb0000000L,fb_plane_size);
   } else if (color == 1) {
      _fmemcpy(fb_plane[0],(void far *)0xb8000000L,fb_plane_size);
   } else {
      GRAFOUT(5,0);
      for (p = 0; p < 4; p++) {
         GRAFOUT(4,p);
         _fmemcpy(fb_plane[p],(void far *)0xa0000000L,fb_plane_size);
      }
      GRAFOUT(4,0);
   }
}


int fb_hrc_bit(x,y)
int x,y;
{
   int r;
   uint off;
   unsigned char mask;

   r = 347 - y;
   off = (uint)(r & 3) * 0x2000U + (uint)(r >> 2) * 90U + ((uint)x >> 3);
   mask = (unsigned char)(0x80 >> (x & 7));
   return((fb_plane[0][off] & mask) ? 1 : 0);
}


int fb_get_color(x,y)
int x,y;
{
   int r,c,x0,y0;
   uint off;
   unsigned char mask;

   if (color == 0) {
      x0 = x & ~1;
      y0 = y & ~1;
      return(fb_hrc_bit(x0,y0) + fb_hrc_bit(x0+1,y0) +
         fb_hrc_bit(x0,y0+1) + fb_hrc_bit(x0+1,y0+1));
   }
   if (color == 1) {
      r = 199 - y;
      off = ((r & 1) ? 0x2000U : 0U) + (uint)(r >> 1) * 80U + ((uint)x >> 2);
      return((fb_plane[0][off] >> ((3 - (x & 3)) * 2)) & 3);
   }
   r = (screen_h-1) - y;
   off = (uint)r * 80U + ((uint)x >> 3);
   mask = (unsigned char)(0x80 >> (x & 7));
   c = 0;
   if (fb_plane[0][off] & mask) c |= 1;
   if (fb_plane[1][off] & mask) c |= 2;
   if (fb_plane[2][off] & mask) c |= 4;
   if (fb_plane[3][off] & mask) c |= 8;
   return(c);
}


void fb_ega_vect(x,y,w,line)
int x,y,w;
char *line;
{
   uint off;
   unsigned char mask,nmask,bit,c,b0,b1,b2,b3;
   unsigned char far *p0;
   unsigned char far *p1;
   unsigned char far *p2;
   unsigned char far *p3;

   off = (uint)((screen_h-1)-y) * 80U + ((uint)x >> 3);
   p0 = fb_plane[0] + off;
   p1 = fb_plane[1] + off;
   p2 = fb_plane[2] + off;
   p3 = fb_plane[3] + off;
   mask = (unsigned char)(0x80 >> (x & 7));

   while (mask == 0x80 && w >= 8) {
      b0 = b1 = b2 = b3 = 0;
      for (bit = 0x80; bit != 0; bit >>= 1) {
         c = (unsigned char)(*line++);
         if (c & 1) b0 |= bit;
         if (c & 2) b1 |= bit;
         if (c & 4) b2 |= bit;
         if (c & 8) b3 |= bit;
      }
      *p0++ = b0;
      *p1++ = b1;
      *p2++ = b2;
      *p3++ = b3;
      w -= 8;
   }

   while (w-- > 0) {
      c = (unsigned char)(*line++);
      nmask = (unsigned char)(~mask);
      if (c & 1) *p0 |= mask; else *p0 &= nmask;
      if (c & 2) *p1 |= mask; else *p1 &= nmask;
      if (c & 4) *p2 |= mask; else *p2 &= nmask;
      if (c & 8) *p3 |= mask; else *p3 &= nmask;
      mask >>= 1;
      if (!mask) {
         p0++; p1++; p2++; p3++;
         mask = 0x80;
      }
   }
}


void fb_cga_vect(x,y,w,line)
int x,y,w;
char *line;
{
   int r1;
   uint off;
   unsigned char mask,c;
   unsigned char far *addr;

   r1 = 199 - y;
   off = ((r1 & 1) ? 0x2000U : 0U) + (uint)(r1 >> 1) * 80U + ((uint)x >> 2);
   addr = fb_plane[0] + off;
   mask = (unsigned char)(0xc0 >> ((x & 3)*2));
   while (w-- > 0) {
      c = (unsigned char)(((*line++ & 3) * 0x55) & mask);
      *addr = (unsigned char)((*addr & ~mask) | c);
      mask >>= 2;
      if (!mask) {
         addr++;
         mask = 0xc0;
      }
   }
}


void fb_hrc_vect(x,y,w,line)
int x,y,w;
char *line;
{
   int col,c2,r1;
   int (*dither)[2];
   uint off;
   unsigned char mask,val;
   unsigned char far *addr;

   r1 = 347 - y;
   c2 = x + w;
   dither = D + (r1 & 1);
   off = (uint)(r1 & 3) * 0x2000U + (uint)(r1 >> 2) * 90U + ((uint)x >> 3);
   addr = fb_plane[0] + off;
   mask = (unsigned char)(0x80 >> (x & 7));
   for (col = x; col < c2; col++) {
      val = (unsigned char)(*line++);
      if ((int)(val % 5) > (*dither)[col & 1]) *addr |= mask;
      else *addr &= (unsigned char)(~mask);
      mask >>= 1;
      if (!mask) {
         addr++;
         mask = 0x80;
      }
   }
}


#define INVTC 0x8f

void draw_box(x1,y1,x2,y2)
int x1,y1,x2,y2;
{
   int x,y,w,h;

   if (x1 < x2) {
      x = x1;
      w = x2-x1+1;
   } else {
      x = x2;
      w = x1-x2+1;
   }
   if (y1 < y2) {
      y = y1;
      h = y2-y1+1;
   } else {
      y = y2;
      h = y1-y2+1;
   }
   h_line(x,y1,w,INVTC);
   h_line(x,y2,w,INVTC);
   v_line(x1,y,h,INVTC);
   v_line(x2,y,h,INVTC);
}


void ibm_mode(m)
int m;
{
   regs.h.ah = 0;
   regs.h.al = m;
   int86(0x10,&regs,&regs);
}


void hrc_graph_mode(void)
{
   hrc_rect(0,0,348,720,0);
   outp(0x3bf,3);
   outp(0x3b8,0x0a);
   outp(0x3b4,0); outp(0x3b5,53);
   outp(0x3b4,1); outp(0x3b5,45);
   outp(0x3b4,2); outp(0x3b5,46);
   outp(0x3b4,3); outp(0x3b5,6);
   outp(0x3b4,4); outp(0x3b5,91);
   outp(0x3b4,5); outp(0x3b5,2);
   outp(0x3b4,6); outp(0x3b5,87);
   outp(0x3b4,7); outp(0x3b5,87);
   outp(0x3b4,8); outp(0x3b5,2);
   outp(0x3b4,9); outp(0x3b5,3);
   outp(0x3b4,10); outp(0x3b5,0);
   outp(0x3b4,11); outp(0x3b5,0);
   outp(0x3b4,12); outp(0x3b5,0);
   outp(0x3b4,13); outp(0x3b5,0);
   outp(0x3b4,14); outp(0x3b5,0);
   outp(0x3b4,15); outp(0x3b5,0);
}


void hrc_text_mode(void)
{
   outp(0x3bf,0);
   outp(0x3b8,0x28);
   outp(0x3b4,0); outp(0x3b5,95);
   outp(0x3b4,1); outp(0x3b5,80);
   outp(0x3b4,2); outp(0x3b5,82);
   outp(0x3b4,3); outp(0x3b5,11);
   outp(0x3b4,4); outp(0x3b5,25);
   outp(0x3b4,5); outp(0x3b5,3);
   outp(0x3b4,6); outp(0x3b5,25);
   outp(0x3b4,7); outp(0x3b5,25);
   outp(0x3b4,8); outp(0x3b5,2);
   outp(0x3b4,9); outp(0x3b5,13);
   outp(0x3b4,10); outp(0x3b5,13);
   outp(0x3b4,11); outp(0x3b5,13);
   outp(0x3b4,12); outp(0x3b5,0);
   outp(0x3b4,13); outp(0x3b5,0);
   outp(0x3b4,14); outp(0x3b5,0);
   outp(0x3b4,15); outp(0x3b5,0);
}


void ega_init_pal(void)
{
   ega_set_pal( 0,000);
   ega_set_pal( 1,004);
   ega_set_pal( 2,044); /* red */
   ega_set_pal( 3,064);
   ega_set_pal( 4,046);
   ega_set_pal( 5,066); /* yellow */
   ega_set_pal( 6,026);
   ega_set_pal( 7,022); /* green */
   ega_set_pal( 8,023);
   ega_set_pal( 9,033); /* cyan */
   ega_set_pal(10,013);
   ega_set_pal(11,031);
   ega_set_pal(12,011); /* blue */
   ega_set_pal(13,015);
   ega_set_pal(14,075); /* magenta */
   ega_set_pal(15,077);
}


void ega_set_pal(idx,color)
int idx,color;
{
   regs.h.ah = 16;
   regs.h.al = 0;
   regs.h.bl = idx;
   regs.h.bh = color;
   int86(0x10,&regs,&regs);
}


void cga_set_pal(id,val)
int id,val;
{
   regs.h.ah = 11;
   regs.h.bh = id;
   regs.h.bl = val;
   int86(0x10,&regs,&regs);
}


void h_line(x,y,w,c)
int x,y,w,c;
{
   int r;

   r = (screen_h-1)-y;
   (*rect)(r,x,r+1,x+w,c);
}


void v_line(x,y,h,c)
int x,y,h,c;
{
   int r;

   r = (screen_h-1)-y;
   (*rect)(r-(h-1),x,r+1,x+1,c);
}


void clear_scr(void)
{
   (*rect)(0,0,screen_h,screen_w,0);
}


/*
ega_vect(x,y,w,line)
int x,y,w;
char *line;
{
   register col,mask;
   int r1 = (MAXROWS-1)-y;
   int c2 = x+w;
   char far *addr = (char far*) (0xa0000000L + COLBYTES * r1 + (x >> 3));

   mask = 0x80 >> (x & 7);
   GRAFOUT(3,0);
   GRAFOUT(5,2);
   for (col = x; col < c2; col++) {
      GRAFOUT(8,mask);
      r1 = *addr;
      *addr = *line++;
      mask >>= 1;
      if (!mask) {
         addr++;
         mask = 0x80;
      }
   }
   GRAFOUT(8,0xff);
   GRAFOUT(5,0);
}
*/


/*
cga_vect(x,y,w,line)
int x,y,w;
char *line;
{
   register col,mask;
   int r1 = 199-y;
   int c2 = x+w;
   char far *addr =
      (char far*) (0xb8000000L
      + (0x2000 * (r1 & 1)) + (80 * (r1 >> 1))
      + (x >> 2));

   mask = 0xc0 >> ((x & 3)*2);
   for (col = x; col < c2; col++) {
      *addr = *addr & ~mask | ((*line++ & 3) * 0x55) & mask;
      mask >>= 2;
      if (!mask) {
         addr++;
         mask = 0xc0;
      }
   }
}
*/


/*
hrc_vect(x,y,w,line)
int x,y,w;
char *line;
{
   register col,mask;
   int r1 = 347-y;
   int c2 = x+w;
   int (*dither)[2] = D+(r1 & 1);
   char far *addr =
      (char far*) (0xb0000000L
      + (0x2000 * (r1 & 3)) + (90 * (r1 >> 2))
      + (x >> 3));

   mask = 0x80 >> (x & 7);
   for (col = x; col < c2; col++) {
      if ((*line++ % 5) > (*dither)[col & 1]) *addr |= mask;
      else *addr &= ~mask;
      mask >>= 1;
      if (!mask) {
         addr++;
         mask = 0x80;
      }
   }
}
*/


void ega_rect(r1,c1,r2,c2,color)
unsigned int r1,c1,r2,c2,color;
{
   char far *addr = (char far*) (0xa0000000L + COLBYTES * r1 + (c1 >> 3));
   int numrows = r2 - r1;
   int numcols = (c2 >> 3) - (c1 >> 3) - 1;
   char lmask  =   0xff >> (c1 & 7);
   char rmask  = ~(0xff >> (c2 & 7));
   register row,col;

   if (color & 0x80) GRAFOUT(3,0x18)
   else GRAFOUT(3,0)
   if (numcols < 0) {
      lmask &= rmask;
      rmask = numcols = 0;
   }
   GRAFOUT(0,color);
   GRAFOUT(1,0x0f);
   for (row = 0; row < numrows; row++) {
      GRAFOUT(8,lmask);
      *(addr++) &= 1;
      GRAFOUT(8,0xff);
      for (col = 0; col < numcols; col++) *(addr++) &= 1;
      GRAFOUT(8,rmask);
      *(addr++) &= 1;
      addr += COLBYTES - 2 - numcols;
   }
   GRAFOUT(0,0);
   GRAFOUT(1,0);
   GRAFOUT(8,0xff);
}


void cga_rect(r1,c1,r2,c2,color)
unsigned int r1,c1,r2,c2,color;
{
   char far *base = (char far*) (0xb8000000L + (c1 >> 2));
   char far *addr;
   int numcols = (c2 >> 2) - (c1 >> 2) - 1;
   char lmask  =   0xff >> ((c1 & 3)*2);
   char rmask  = ~(0xff >> ((c2 & 3)*2));
   int c;
   register row,col;

   if (numcols < 0) {
      lmask &= rmask;
      rmask = numcols = 0;
   }
   if (color & 0x80) {
      for (row = r1; row < r2; row++) {
         addr = base + (0x2000 * (row & 1)) + (80 * (row >> 1));
         *(addr++) ^= lmask;
         for (col = 0; col < numcols; col++) *(addr++) ^= 0xff;
         *(addr++) ^= rmask;
      }
   } else {
      c = ((color & 3) * 0x55);
      for (row = r1; row < r2; row++) {
         addr = base + (0x2000 * (row & 1)) + (80 * (row >> 1));
         *addr = *addr & ~lmask | c & lmask; addr++;
         for (col = 0; col < numcols; col++) *(addr++) = c;
         *addr = *addr & ~rmask | c & rmask;
      }
   }
}


void hrc_rect(r1,c1,r2,c2,color)
unsigned int r1,c1,r2,c2,color;
{
   char far *base = (char far*) (0xb0000000L + (c1 >> 3));
   char far *addr;
   int numcols = (c2 >> 3) - (c1 >> 3) - 1;
   char lmask  =   0xff >> (c1 & 7);
   char rmask  = ~(0xff >> (c2 & 7));
   int c;
   register row,col;

   if (numcols < 0) {
      lmask &= rmask;
      rmask = numcols = 0;
   }
   if (color & 0x80) {
      for (row = r1; row < r2; row++) {
         addr = base + (0x2000 * (row & 3)) + (90 * (row >> 2));
         *(addr++) ^= lmask;
         for (col = 0; col < numcols; col++) *(addr++) ^= 0xff;
         *(addr++) ^= rmask;
      }
   } else {
      c = ((color & 1) * 0xff);
      for (row = r1; row < r2; row++) {
         addr = base + (0x2000 * (row & 3)) + (90 * (row >> 2));
         *addr = *addr & ~lmask | c & lmask; addr++;
         for (col = 0; col < numcols; col++) *(addr++) = c;
         *addr = *addr & ~rmask | c & rmask;
      }
   }
}


#include "sreset.arr"

#include "flboot.arr"

#include "flload.arr"

#include "ident.arr"

#include "mandel.arr"

#include "smallman.arr"


void boot_mandel(void)
{
   int fxp,only_2k,nnodes;

   rst_adpt(TRUE);
   if (!load_buf(sreset,sizeof(sreset))) quit_program(1);
   if (!load_buf(flboot,sizeof(flboot))) quit_program(1);
   if (!load_buf(flload,sizeof(flload))) quit_program(1);
   if (!load_buf(ident,sizeof(ident))) quit_program(1);
   if (!tbyte_out(0)) {
      printf(" -- timeout sending execute\n");
      quit_program(1);
   }
   if (!tbyte_out(0)) {
      printf(" -- timeout sending id\n");
      quit_program(1);
   }
   only_2k = (int)word_in();
   nnodes  = (int)word_in();
   fxp     = (int)word_in();
   net_fxp = fxp;
   printf("\nnodes found: %d",nnodes);
   if (only_2k) printf("\n%d nodes have only 2K RAM",only_2k);
   printf("\nusing %s-point arith.\n",
      fxp ? "fixed" : "floating");
   if (only_2k) {
      if (!load_buf(smallman,sizeof(smallman))) quit_program(1);
      if (!tbyte_out(0)) {
         printf(" -- timeout sending execute\n");
         quit_program(1);
      }
   } else {
      if (!load_buf(mandel,sizeof(mandel))) quit_program(1);
      if (!tbyte_out(0)) {
         printf(" -- timeout sending execute\n");
         quit_program(1);
      }
      word_in();    /*throw away nnodes*/
      word_in();    /*throw away fixed point*/
   }
}


/* return TRUE if loaded ok, FALSE if error. */

int load_buf(buf,bcnt)
char *buf;
int bcnt;
{
   int wok,len;

   do {
      len = (bcnt > 255) ? 255 : bcnt;
      bcnt -= len;
      wok = tbyte_out(len);
      if (wok) {
         while (len-- && (wok = tbyte_out(*buf++)) != 0);
      }
   } while (bcnt && wok);
   if (!wok) printf(" -- timeout loading network\n");
   return(wok);
}
