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
*  Portions and updates Copyright (C) 1991-1995 Parham Data Products.       *
*  All rights reserved.                                                     *
*  Mandelbrot Renderer v2.3 for Parham Data Products 8401 Transputer board  *
*  and other B004 compatibles.                                              *
****************************************************************************/
/****************************************************************************
* This program man.c is the main part of mandelbrot. By default it detects  *
* and selects the best supported VESA SVGA/RGB TrueColor, VGA, EGA, CGA, or *
* Hercules display mode (or prompts via -m), manages the XMS/conventional   *
* off-screen frame buffer, and drives the network of transputers.           *
****************************************************************************/


#include <dos.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <conio.h>
#include <alloc.h>
#include <mem.h>
#include <time.h>
#include <math.h>
#include <fcntl.h>
#include <share.h>
#include <io.h>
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
#define BLANK_MINS    5

#define MAX_VESA_MODES 40
#define GRAD_CYCLE     85

#define HIR  2.5
#define LOR  3.0e-14
#define f(x) sqrt(log(x)-log(LOR)+1.0)

typedef unsigned int uint;

typedef struct {
   char sig[4];
   uint version;
   char far *oem_str;
   unsigned char caps[4];
   uint far *mode_ptr;
   uint total_mem;
   unsigned char pad[492];
} VbeInfoBlock;

typedef struct {
   uint mode_attr;
   unsigned char win_a_attr;
   unsigned char win_b_attr;
   uint win_gran;
   uint win_size;
   uint win_a_seg;
   uint win_b_seg;
   void (far *win_func)(void);
   uint pitch;
   uint x_res;
   uint y_res;
   unsigned char x_char;
   unsigned char y_char;
   unsigned char num_planes;
   unsigned char bpp;
   unsigned char num_banks;
   unsigned char mem_model;
   unsigned char bank_size;
   unsigned char num_pages;
   unsigned char reserved1;
   unsigned char r_size;
   unsigned char r_pos;
   unsigned char g_size;
   unsigned char g_pos;
   unsigned char b_size;
   unsigned char b_pos;
   unsigned char pad[219];
} VbeModeInfo;

typedef struct {
   uint mode_num;
   uint w;
   uint h;
   uint pitch;
   uint gran_step;
   uint win_seg;
   uint read_seg;
   unsigned char bpp;
   unsigned char bytes_pp;
   unsigned char write_win;
   unsigned char read_win;
   unsigned char dual_win;
   unsigned char r_size;
   unsigned char r_pos;
   unsigned char g_size;
   unsigned char g_pos;
   unsigned char b_size;
   unsigned char b_pos;
} VesaModeDesc;

typedef struct {
   unsigned long length;
   uint src_handle;
   unsigned long src_offset;
   uint dst_handle;
   unsigned long dst_offset;
} XmsMove;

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
void init_blank_timeout(void);
void get_win_dir(char *);
int open_ro_shared(char *);
uint rd_u16(unsigned char far *);
unsigned long rd_u32(unsigned char far *);
int read_creg_desktop(char *,long *,int *,int *);
void read_ini_ss(char *,char *,int *,long *,int *);
void mouse_init(void);
void mouse_sync(void);
int check_mouse(int *);
void poll_idle(void);
int read_raw_key(void);
int get_key(void);
void flush_keys(void);
void waitsec(int);
void blank_screen(void);
void wake_screen(void);
void redraw_screen(int);
int ctrl_c_handler(void);
void restore_hardware(void);
void quit_program(int);
int detect_legacy_adapter(void);
char *legacy_label(int);
void detect_vesa_modes(void);
void try_add_vesa_mode(uint,VbeModeInfo far *,uint,unsigned long);
void select_video_mode(int);
char *bpp_label(int);
int enter_vesa_mode(int);
void vesa_init_pal(void);
void vesa_load_dac(void);
void vesa_blit_disp(void);
unsigned long pack_truecolor(uint,uint,uint);
void vesa_set_bank(uint);
void vesa_write_bytes(unsigned long,unsigned char far *,uint);
void vesa_xor_span(unsigned long,uint);
void vesa_format_pixels(unsigned char far *,unsigned char far *,int);
void first_frame_vect(int,int,int,char *);
void vesa_vram_vect(int,int,int,char *);
void vesa_scr_vect(int,int,int,char *);
void fb_vesa_vect(int,int,int,char *);
void fb_vesa_put(uint,int,int,int,char *);
void fb_vesa_get_span(int,int,int,unsigned char far *);
void vesa_rect(uint,uint,uint,uint,uint);
void init_fbuf(void);
void free_fbuf(void);
void clear_fbuf(void);
void save_legacy_disp(void);
void load_legacy_disp(void);
void blit_legacy_disp(void);
void swap_fbuf(void);
void vram_to_fbuf(void);
int fb_get_color(int,int);
int fb_hrc_bit(int,int);
void fb_ega_vect(int,int,int,char *);
void fb_cga_vect(int,int,int,char *);
void fb_hrc_vect(int,int,int,char *);
void paint_box(int,int,int,int);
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
extern int xms_init(void);
extern uint xms_free_kb(void);
extern uint xms_alloc(uint);
extern void xms_free(uint);
extern int xms_move(void *);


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
static int want_menu = FALSE;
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
static int in_offscreen = FALSE;
static int screen_blanked = FALSE;
static int mouse_avail = FALSE;
static uint mouse_btns = 0;
static uint last_poll_tick = 0;
static int blank_mins = BLANK_MINS;
static long blank_secs = (long)BLANK_MINS * 60L;
static long last_input_time = 0L;
static int box_visible = FALSE;
static int box_x1;
static int box_y1;
static int box_x2;
static int box_y2;

static int fb_planes = 0;
static uint fb_plane_size = 0;
static unsigned char far *fb_plane[5];

static int xms_ready = FALSE;
static int xms_active = FALSE;
static int xms_double = FALSE;
static uint xms_disp = 0;
static uint xms_work = 0;
static uint xms_kb = 0;

static int vesa_count = 0;
static int vesa_idx = -1;
static VesaModeDesc vesa_modes[MAX_VESA_MODES];
static VesaModeDesc vesa_cur;
static uint vesa_cur_bank = 0xFFFFU;
static unsigned char far *vesa_scan_buf = NULL;
static unsigned char far *vesa_idx_row = NULL;
static unsigned char pal_r[256];
static unsigned char pal_g[256];
static unsigned char pal_b[256];
static unsigned long tc_lut[256];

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
   int i,start_key = 0,aok = 1;
   char *s,ch;

   ctrlbrk(ctrl_c_handler);
   srand((unsigned)time(NULL));
   time(&last_input_time);

   printf("Mandelbrot Renderer v2.3 for Parham Data Products 8401 Transputer board\nand other B004 compatibles.\n\n");
   printf("Original work Copyright (C) 1988 Computer System Architects.\nAll rights reserved.\n");
   printf("Portions and updates Copyright (C) 1995 Parham Data Products.\nAll rights reserved.\n\n");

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

            case 'd':
               aok &= sscanf(s+1,"%d",&dc) == 1;
               if (aok) s++;
               aok &= (dc >= 1) && (dc <= 3);
               break;

            case 'i':
               if (i >= argc) {
                  aok = 0;
                  break;
               }
               aok &= sscanf(argv[++i],"%i",&mxcnt) == 1 && *(s+1) == '\0';
               break;

            case 'm':
               want_menu = TRUE;
               break;

            case 'p':
               data_in = dma_in;
               dc = DMA_CHAN;
               break;

            case 's':
               if (*(s+1) != '\0') {
                  aok &= sscanf(s+1,"%d%c",&blank_mins,&ch) == 1 &&
                     blank_mins >= 0 && blank_mins <= 1440;
                  s += strlen(s) - 1;
               } else if (i+1 >= argc) {
                  aok = 0;
               } else {
                  aok &= sscanf(argv[++i],"%d%c",&blank_mins,&ch) == 1 &&
                     blank_mins >= 0 && blank_mins <= 1440;
               }
               break;

            case 't':
               host = 1;
               break;

            default:
               aok = 0;
               break;
         }
      }
   }

   aok &= i == argc;
   if (!aok) {
      printf("Usage: man [-b #] [-i #] [-s #] [-a[#]d#mpt]\n");
      printf("  -a  auto-zoom, coord. from file 'man.dat', # sec. pause\n");
      printf("  -b  link adaptor base address, # is base (default 0x150)\n");
      printf("  -d  DMA channel, # can be 1-3 (default 1)\n");
      printf("  -i  max. iteration count, # is iter. (default variable)\n");
      printf("  -m  choose video mode from menu (default: auto-detect best mode)\n");
      printf("  -p  use DMA link transfers on default channel 1\n");
      printf("  -s  screen blanker timeout in minutes, 0=off (default 5)\n");
      printf("  -t  use host, no transputers (default transputers)\n");
      quit_program(1);
   }

   xms_ready = xms_init();
   init_blank_timeout();
   detect_vesa_modes();
   select_video_mode(want_menu);

   if (!host) {
      init_lkio(lb,dc,dc);
      lkio_ready = TRUE;
      boot_mandel();
      scan = scan_tran;
   }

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

   if (color == 4 && !enter_vesa_mode(vesa_idx)) {
      color = detect_legacy_adapter();
   }

   if (color == 0) {
      rect = hrc_rect;
      scr_vect = hrc_vect;
      fb_vect = fb_hrc_vect;
      screen_w = 720; screen_h = 348;
      hrc_graph_mode();
   } else if (color == 1) {
      rect = cga_rect;
      scr_vect = cga_vect;
      fb_vect = fb_cga_vect;
      screen_w = 320; screen_h = 200;
      ibm_mode(4);
      cga_set_pal(1,1);
   } else if (color == 2) {
      rect = ega_rect;
      scr_vect = ega_vect;
      fb_vect = fb_ega_vect;
      screen_w = 640; screen_h = 350;
      ibm_mode(16);
      ega_init_pal();
   } else if (color == 3) {
      rect = ega_rect;
      scr_vect = vga_vect;
      fb_vect = fb_ega_vect;
      screen_w = 640; screen_h = 480;
      ibm_mode(18);
      ega_init_pal();
   } else if (color == 4) {
      rect = vesa_rect;
      scr_vect = vesa_scr_vect;
      fb_vect = fb_vesa_vect;
      screen_w = (int)vesa_cur.w;
      screen_h = (int)vesa_cur.h;
      vesa_init_pal();
   }
   vect = scr_vect;
   in_graphics = TRUE;
   screen_blanked = FALSE;
   mouse_init();
   last_poll_tick = *(uint far *)MK_FP(0x0040,0x006C);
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
            redraw_screen(TRUE);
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
      if (!render_frame()) break;
      if (kbhit()) {
         if (screen_blanked) {
            (void)read_raw_key();
            wake_screen();
         } else {
            break;
         }
      }
      waitsec(ps);
      if (kbhit()) {
         if (screen_blanked) {
            (void)read_raw_key();
            wake_screen();
         } else {
            break;
         }
      }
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
      poll_idle();
      while (kbhit()) {
         if (screen_blanked) {
            (void)read_raw_key();
            wake_screen();
         } else {
            k = read_raw_key();
            if (k == ESC) {
               in_auto_explore = FALSE;
               return;
            }
            if (k == END) quit_program(0);
         }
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
      in_offscreen = FALSE;
      vect = first_frame_vect;
      (*scan)();
      if (color < 4) save_legacy_disp();
      has_image = TRUE;
      return(TRUE);
   }
   in_offscreen = TRUE;
   clear_fbuf();
   vect = fb_vect;
   (*scan)();
   in_offscreen = FALSE;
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
         if (screen_blanked) {
            (void)read_raw_key();
            wake_screen();
         } else {
            k = read_raw_key();
            if (k == END) quit_program(0);
            if (k == ESC) render_aborted = TRUE;
            if (k == 'a' || k == 'A') queued_auto = TRUE;
         }
      } else {
         poll_idle();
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
   int x,y,k,cnt,maxcnt,multiple;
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
            cnt = iterate(cx,cy,maxcnt);
            if (color == 4 && cnt != 0) {
               buf[i] = (unsigned char)(1 + ((cnt-1) % 255));
            } else {
               buf[i] = (unsigned char)cnt;
            }
         }
         (*vect)(x,y,pixvec,(char *)buf);
         if (kbhit()) {
            if (screen_blanked) {
               (void)read_raw_key();
               wake_screen();
            } else {
               k = read_raw_key();
               if (k == END) quit_program(0);
               if (k == ESC) {
                  render_aborted = TRUE;
                  return;
               }
               if (k == 'a' || k == 'A') queued_auto = TRUE;
            }
         } else {
            poll_idle();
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
   if (color == 4) {
      prop_fac = 1.0;
   } else {
      prop_fac = (ASPECT_R/((double)screen_h/(double)screen_w));
   }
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
   int gx,gy,sx,sy,c,bkt,prev_c;
   int blk_cnt,dist_cnt,chg_cnt;
   int prev_row[10];
   uint color_mask,bit;

   blk_cnt = 0;
   dist_cnt = 0;
   chg_cnt = 0;
   color_mask = 0;

   for (gy = 0; gy < 10; gy++) {
      sy = ty + (gy*(boxh-1))/9;
      if (color == 4) {
         fb_vesa_get_span(tx,sy,boxw,vesa_idx_row);
      }
      prev_c = -1;
      for (gx = 0; gx < 10; gx++) {
         sx = tx + (gx*(boxw-1))/9;
         if (color == 4) {
            c = (int)vesa_idx_row[sx - tx];
            if (c == 0) {
               blk_cnt++;
               bkt = 0;
            } else {
               bkt = 1 + (((c-1) % GRAD_CYCLE) * 15) / GRAD_CYCLE;
            }
         } else {
            c = fb_get_color(sx,sy);
            if (c == 0) blk_cnt++;
            bkt = c & 15;
         }
         bit = (uint)(1U << (bkt & 15));
         if (!(color_mask & bit)) {
            color_mask |= bit;
            dist_cnt++;
         }
         if (prev_c >= 0 && bkt != prev_c) chg_cnt++;
         if (gy > 0 && bkt != prev_row[gx]) chg_cnt++;
         prev_c = bkt;
         prev_row[gx] = bkt;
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


/*
 * When running inside a Windows 3.x/95 DOS session, inspect Windows'
 * screen-saver configuration (USER.DAT CREG registry hive, SYSTEM.INI, and
 * WIN.INI). If Windows has an active screen saver set to fire at or near
 * blank_secs or sooner, shorten blank_secs so man.exe parks in standard
 * 80x25 text mode 15 seconds before Windows' screen saver engages.
 */
void init_blank_timeout(void)
{
   char windir[84],path[128],best_prof[128];
   struct find_t ff;
   int fd,has_prof,reg_active,reg_scr,sys_scr,ini_active,is_active;
   uint fdate,ftime;
   unsigned long stamp,best_stamp;
   long reg_timeout,ini_timeout,timeout;

   if (blank_mins <= 0) {
      blank_secs = 0L;
      return;
   }
   blank_secs = (long)blank_mins * 60L;

   regs.x.ax = 0x1600;
   int86(0x2F,&regs,&regs);
   if (regs.h.al == 0x00 || regs.h.al == 0x80) return;

   get_win_dir(windir);

   reg_timeout = 0L;
   reg_active = -1;
   reg_scr = -1;
   sys_scr = -1;
   ini_timeout = 0L;
   ini_active = -1;

   has_prof = FALSE;
   best_stamp = 0UL;
   sprintf(path,"%s\\PROFILES\\*.*",windir);
   if (_dos_findfirst(path,_A_SUBDIR | _A_HIDDEN | _A_SYSTEM,&ff) == 0) {
      do {
         if ((ff.attrib & _A_SUBDIR) != 0 && ff.name[0] != '.') {
            sprintf(path,"%s\\PROFILES\\%s\\USER.DAT",windir,ff.name);
            fd = open_ro_shared(path);
            if (fd >= 0) {
               fdate = 0;
               ftime = 0;
               _dos_getftime(fd,&fdate,&ftime);
               _dos_close(fd);
               stamp = ((unsigned long)fdate << 16) | (unsigned long)ftime;
               if (!has_prof || stamp >= best_stamp) {
                  best_stamp = stamp;
                  strcpy(best_prof,path);
                  has_prof = TRUE;
               }
            }
         }
      } while (_dos_findnext(&ff) == 0);
   }

   if (has_prof) {
      (void)read_creg_desktop(best_prof,&reg_timeout,&reg_active,&reg_scr);
   }
   if (reg_timeout <= 0L) {
      sprintf(path,"%s\\USER.DAT",windir);
      if (!read_creg_desktop(path,&reg_timeout,&reg_active,&reg_scr)) {
         sprintf(path,"%s\\USER.DA0",windir);
         (void)read_creg_desktop(path,&reg_timeout,&reg_active,&reg_scr);
      }
   }

   sprintf(path,"%s\\SYSTEM.INI",windir);
   read_ini_ss(path,"boot",&sys_scr,NULL,NULL);

   sprintf(path,"%s\\WIN.INI",windir);
   read_ini_ss(path,"windows",NULL,&ini_timeout,&ini_active);

   timeout = (reg_timeout > 0L) ? reg_timeout : ini_timeout;
   if (reg_active == 0 || (reg_active < 0 && ini_active == 0)) {
      is_active = FALSE;
   } else if (sys_scr == 0 && reg_scr <= 0) {
      is_active = FALSE;
   } else if (sys_scr == 1 || reg_scr == 1 || reg_active == 1 ||
      ini_active == 1) {
      is_active = TRUE;
   } else {
      is_active = FALSE;
   }

   if (is_active && timeout > 0L && timeout <= blank_secs + 15L) {
      if (timeout > 25L) {
         blank_secs = timeout - 15L;
      } else if (timeout > 10L) {
         blank_secs = timeout - 5L;
      } else {
         blank_secs = 5L;
      }
   }
}


void get_win_dir(buf)
char *buf;
{
   int i,len;
   char *val;

   val = NULL;
   for (i = 0; environ[i] != NULL; i++) {
      if (strnicmp(environ[i],"windir=",7) == 0) {
         val = environ[i] + 7;
         break;
      }
      if (val == NULL && strnicmp(environ[i],"winbootdir=",11) == 0) {
         val = environ[i] + 11;
      }
   }
   if (val == NULL || *val == '\0') {
      strcpy(buf,"C:\\WINDOWS");
      return;
   }
   strncpy(buf,val,79);
   buf[79] = '\0';
   len = (int)strlen(buf);
   while (len > 3 && (buf[len-1] == '\\' || buf[len-1] == '/')) {
      buf[--len] = '\0';
   }
}


int open_ro_shared(path)
char *path;
{
   int fd;

   if (_dos_open(path,O_RDONLY | SH_DENYNO,&fd) == 0) {
      return(fd);
   }
   if (_dos_open(path,O_RDONLY,&fd) == 0) {
      return(fd);
   }
   return(-1);
}


uint rd_u16(p)
unsigned char far *p;
{
   return((uint)p[0] | ((uint)p[1] << 8));
}


unsigned long rd_u32(p)
unsigned char far *p;
{
   return((unsigned long)rd_u16(p) | ((unsigned long)rd_u16(p+2) << 16));
}


/*
 * Parse active "Desktop" key entries inside a Windows 95 CREG (USER.DAT)
 * registry hive to extract ScreenSaveTimeOut, ScreenSaveActive, and
 * SCRNSAVE.EXE without requiring protected-mode Win32 APIs.
 */
int read_creg_desktop(path,timeout,active,has_scr)
char *path;
long *timeout;
int *active,*has_scr;
{
   int fd,found;
   unsigned char hdr[32],khdr[20];
   char kname[8],nbuf[32],dbuf[64];
   unsigned char far *vbuf;
   uint nread,rgdb_num,max_blks,blk,ent_idx,klen,nvals;
   uint to_read,vpos,v,nlen,dlen,clen,j;
   unsigned long blk_off,blk_size,unused_size,used_end;
   unsigned long pos,ent_off,ent_size,rem,vtype;
   long val;

   fd = open_ro_shared(path);
   if (fd < 0) return(FALSE);

   if (_dos_read(fd,hdr,32,&nread) != 0 || nread != 32 ||
      hdr[0] != 'C' || hdr[1] != 'R' || hdr[2] != 'E' || hdr[3] != 'G') {
      _dos_close(fd);
      return(FALSE);
   }

   vbuf = (unsigned char far *)farmalloc(8192UL);
   if (vbuf == NULL) {
      _dos_close(fd);
      return(FALSE);
   }

   found = FALSE;
   blk_off = rd_u32(hdr+8);
   rgdb_num = rd_u16(hdr+16);
   max_blks = (rgdb_num > 0U && rgdb_num < 1024U) ? rgdb_num : 1024U;

   for (blk = 0; blk < max_blks; blk++) {
      if (lseek(fd,(long)blk_off,SEEK_SET) != (long)blk_off) break;
      if (_dos_read(fd,hdr,32,&nread) != 0 || nread != 32) break;
      if (hdr[0] != 'R' || hdr[1] != 'G' || hdr[2] != 'D' || hdr[3] != 'B') {
         break;
      }
      blk_size = rd_u32(hdr+4);
      unused_size = rd_u32(hdr+8);
      if (blk_size < 32UL || blk_size > 0x40000UL) break;
      used_end = (unused_size <= blk_size - 32UL) ?
         (blk_size - unused_size) : blk_size;

      pos = 32UL;
      while (pos + 20UL <= used_end) {
         ent_off = blk_off + pos;
         if (lseek(fd,(long)ent_off,SEEK_SET) != (long)ent_off) break;
         if (_dos_read(fd,khdr,20,&nread) != 0 || nread != 20) break;
         ent_size = rd_u32(khdr);
         ent_idx = rd_u16(khdr+4);
         klen = rd_u16(khdr+12);
         nvals = rd_u16(khdr+14);
         if (ent_size < 20UL || pos + ent_size > blk_size) break;
         pos += ent_size;

         if (ent_idx == 0xFFFFU || klen != 7U || nvals == 0U ||
            nvals > 512U || ent_size <= 27UL) {
            continue;
         }
         if (_dos_read(fd,kname,7,&nread) != 0 || nread != 7) continue;
         kname[7] = '\0';
         if (stricmp(kname,"Desktop") != 0) continue;

         rem = ent_size - 27UL;
         to_read = (rem > 8192UL) ? 8192U : (uint)rem;
         if (_dos_read(fd,vbuf,to_read,&nread) != 0 || nread < 12U) continue;

         vpos = 0;
         for (v = 0; v < nvals && vpos + 12U <= nread; v++) {
            vtype = rd_u32(vbuf+vpos);
            nlen = rd_u16(vbuf+vpos+8);
            dlen = rd_u16(vbuf+vpos+10);
            if ((unsigned long)vpos + 12UL + (unsigned long)nlen +
               (unsigned long)dlen > (unsigned long)nread) {
               break;
            }
            if (nlen > 0U && nlen < 31U) {
               for (j = 0; j < nlen; j++) {
                  nbuf[j] = (char)vbuf[vpos+12U+j];
               }
               nbuf[nlen] = '\0';
               clen = (dlen < 63U) ? dlen : 63U;
               for (j = 0; j < clen; j++) {
                  dbuf[j] = (char)vbuf[vpos+12U+nlen+j];
               }
               dbuf[clen] = '\0';

               if ((vtype == 4UL || vtype == 3UL) && dlen == 4U &&
                  (dbuf[0] < '0' || dbuf[0] > '9')) {
                  val = (long)rd_u32(vbuf+vpos+12U+nlen);
               } else {
                  val = atol(dbuf);
               }

               if (stricmp(nbuf,"ScreenSaveTimeOut") == 0 && val > 0L) {
                  *timeout = val;
                  found = TRUE;
               } else if (stricmp(nbuf,"ScreenSaveActive") == 0) {
                  *active = (val != 0L) ? 1 : 0;
                  found = TRUE;
               } else if (stricmp(nbuf,"SCRNSAVE.EXE") == 0) {
                  *has_scr = (dlen > 0U && dbuf[0] != '\0' &&
                     dbuf[0] != ' ') ? 1 : 0;
                  found = TRUE;
               }
            }
            vpos += (uint)(12U + nlen + dlen);
         }
      }
      blk_off += blk_size;
   }

   farfree(vbuf);
   _dos_close(fd);
   return(found);
}


void read_ini_ss(path,want_sec,scr_state,timeout,active)
char *path,*want_sec;
int *scr_state,*active;
long *timeout;
{
   int fd,in_sec,llen,done;
   char chunk[512],line[160];
   char *p,*eq,*end,*val;
   uint nread,idx;
   long t;

   fd = open_ro_shared(path);
   if (fd < 0) return;

   in_sec = FALSE;
   llen = 0;
   done = FALSE;
   while (!done) {
      if (_dos_read(fd,chunk,sizeof(chunk),&nread) != 0 || nread == 0) {
         done = TRUE;
         nread = 0;
      }
      for (idx = 0; idx <= nread; idx++) {
         if (idx < nread && chunk[idx] != '\r' && chunk[idx] != '\n') {
            if (llen < (int)sizeof(line)-1) {
               line[llen++] = chunk[idx];
            }
            continue;
         }
         if (idx == nread && !done) break;
         if (llen == 0) continue;

         line[llen] = '\0';
         llen = 0;
         p = line;
         while (*p == ' ' || *p == '\t') p++;
         if (*p == '\0' || *p == ';') continue;

         if (*p == '[') {
            end = strchr(p+1,']');
            if (end != NULL) {
               *end = '\0';
               in_sec = (stricmp(p+1,want_sec) == 0);
               if (in_sec && scr_state != NULL && *scr_state < 0) {
                  *scr_state = 0;
               }
            }
         } else if (in_sec) {
            eq = strchr(p,'=');
            if (eq != NULL) {
               end = eq;
               while (end > p && (end[-1] == ' ' || end[-1] == '\t')) {
                  end--;
               }
               *end = '\0';
               val = eq + 1;
               while (*val == ' ' || *val == '\t') val++;
               end = val + strlen(val);
               while (end > val && (end[-1] == ' ' || end[-1] == '\t')) {
                  end--;
               }
               *end = '\0';

               if (scr_state != NULL && stricmp(p,"SCRNSAVE.EXE") == 0) {
                  *scr_state = (*val != '\0' && *val != ';') ? 1 : 0;
               } else if (timeout != NULL &&
                  stricmp(p,"ScreenSaveTimeOut") == 0) {
                  t = atol(val);
                  if (t > 0L) *timeout = t;
               } else if (active != NULL &&
                  stricmp(p,"ScreenSaveActive") == 0) {
                  *active = (atol(val) != 0L) ? 1 : 0;
               }
            }
         }
      }
   }

   _dos_close(fd);
}


void mouse_init(void)
{
   unsigned char far *vec;

   mouse_avail = FALSE;
   mouse_btns = 0;
   vec = (unsigned char far *)getvect(0x33);
   if (vec == NULL || *vec == 0xCF) return;

   regs.x.ax = 0x0021;
   int86(0x33,&regs,&regs);
   if (regs.x.ax != 0xFFFFU) {
      regs.x.ax = 0x0000;
      int86(0x33,&regs,&regs);
   }
   if (regs.x.ax == 0xFFFFU) {
      mouse_avail = TRUE;
      mouse_sync();
   }
}


void mouse_sync(void)
{
   if (!mouse_avail) return;
   regs.x.ax = 0x000B;
   int86(0x33,&regs,&regs);
   regs.x.ax = 0x0003;
   int86(0x33,&regs,&regs);
   mouse_btns = regs.x.bx & 7U;
}


int check_mouse(clicked)
int *clicked;
{
   int dx,dy,moved;
   uint btns;

   *clicked = FALSE;
   if (!mouse_avail) return(FALSE);

   regs.x.ax = 0x000B;
   int86(0x33,&regs,&regs);
   dx = (int)regs.x.cx;
   dy = (int)regs.x.dx;

   regs.x.ax = 0x0003;
   int86(0x33,&regs,&regs);
   btns = regs.x.bx & 7U;

   if ((btns & ~mouse_btns) != 0) {
      *clicked = TRUE;
   }
   moved = (dx < -2 || dx > 2 || dy < -2 || dy > 2 || btns != mouse_btns);
   mouse_btns = btns;
   if (moved) {
      time(&last_input_time);
      return(TRUE);
   }
   return(FALSE);
}


/*
 * Monitor idle timeout and mouse movement/clicks, throttled via the 18.2 Hz
 * BIOS tick counter (0040:006Ch). While blanked in standard Mode 3 text mode,
 * waits strictly for foreground keyboard or mouse activity before re-entering
 * graphics mode.
 */
void poll_idle(void)
{
   uint tick;
   long now;
   int moved,clicked;

   if (!in_graphics) return;
   tick = *(uint far *)MK_FP(0x0040,0x006C);
   if ((uint)(tick - last_poll_tick) < 2U) return;
   last_poll_tick = tick;

   moved = check_mouse(&clicked);

   if (screen_blanked) {
      if (moved) {
         wake_screen();
      }
      return;
   }

   if (clicked) {
      redraw_screen(TRUE);
      return;
   }

   if (blank_secs > 0L) {
      time(&now);
      if ((now - last_input_time) >= blank_secs) {
         blank_screen();
      }
   }
}


int read_raw_key(void)
{
   int c;

   c = getch();
   time(&last_input_time);
   if (c != 0) {
      if (c == CTRL_C) quit_program(0);
      return(c);
   }
   return(0x100 + getch());
}


int get_key(void)
{
   int c;

   if (!in_graphics) {
      return(read_raw_key());
   }
   loop {
      while (!kbhit()) {
         poll_idle();
      }
      c = read_raw_key();
      if (screen_blanked) {
         wake_screen();
         continue;
      }
      return(c);
   }
}


void flush_keys(void)
{
   while (kbhit()) {
      (void)read_raw_key();
      if (screen_blanked) {
         wake_screen();
      }
   }
}


void waitsec(s)
int s;
{
   long start,now;

   time(&start);
   do {
      if (kbhit()) {
         if (screen_blanked) {
            (void)read_raw_key();
            wake_screen();
         } else {
            break;
         }
      }
      poll_idle();
      time(&now);
   } while ((now-start) < s);
}


/*
 * Park display in standard 80x25 text mode (Mode 3) cleared to pure black
 * with hidden cursor after blank_secs of no keyboard or mouse activity.
 * Leaving VESA SVGA mode allows a Windows 95 screen saver to engage and
 * return cleanly while off-screen rendering continues in XMS.
 */
void blank_screen(void)
{
   if (!in_graphics || screen_blanked) return;
   screen_blanked = TRUE;
   ibm_mode(3);
   if (color == 0) hrc_text_mode();
   regs.x.ax = 0x0600;
   regs.h.bh = 0x00;
   regs.x.cx = 0x0000;
   regs.x.dx = 0x184F;
   int86(0x10,&regs,&regs);
   regs.h.ah = 0x01;
   regs.x.cx = 0x2000;
   int86(0x10,&regs,&regs);
   mouse_sync();
}


void wake_screen(void)
{
   if (!screen_blanked) return;
   screen_blanked = FALSE;
   time(&last_input_time);
   redraw_screen(TRUE);
}


void redraw_screen(reset_mode)
int reset_mode;
{
   if (!in_graphics) return;
   screen_blanked = FALSE;

   if (reset_mode) {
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
      } else if (color == 4) {
         regs.x.ax = 0x4F02;
         regs.x.bx = vesa_cur.mode_num & 0x3FFFU;
         int86(0x10,&regs,&regs);
         vesa_cur_bank = 0xFFFFU;
         vesa_load_dac();
      }
   }

   if (color == 4) {
      vesa_blit_disp();
   } else {
      blit_legacy_disp();
   }
   if (box_visible) {
      paint_box(box_x1,box_y1,box_x2,box_y2);
   }
   mouse_sync();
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
      screen_blanked = FALSE;
      box_visible = FALSE;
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


/*--------------------- VESA VBE SVGA & XMS Frame Buffer --------------------*/

/*
 * Standard VESA 1.0-2.0 graphics mode numbers probed in addition to the
 * OEM VBE mode table (640x480 up to 1280x1024 in 8/15/16/24/32-bit color).
 */
static uint std_vesa_list[] = {
   0x101,0x103,0x105,0x107,
   0x110,0x111,0x112,0x113,0x114,0x115,
   0x116,0x117,0x118,0x119,0x11A,0x11B,
   0xFFFFU
};


/*
 * Detect best non-VESA display adapter via standard BIOS calls:
 * returns 3 (VGA), 2 (EGA), 1 (CGA), or 0 (Hercules monochrome).
 */
int detect_legacy_adapter(void)
{
   regs.x.ax = 0x1A00;
   int86(0x10,&regs,&regs);
   if (regs.h.al == 0x1A && (regs.h.bl == 7 || regs.h.bl == 8)) {
      return(3);
   }

   regs.h.ah = 0x12;
   regs.h.bl = 0x10;
   int86(0x10,&regs,&regs);
   if (regs.h.bl != 0x10) {
      return(2);
   }

   int86(0x11,&regs,&regs);
   if ((regs.x.ax & 0x0030U) == 0x0030U) {
      return(0);
   }
   return(1);
}


char *legacy_label(mode)
int mode;
{
   if (mode == 0) return("Hercules 720x348 monochrome");
   if (mode == 1) return("CGA 320x200 4-color");
   if (mode == 2) return("EGA 640x350 16-color");
   return("VGA 640x480 16-color");
}


/*
 * Query VESA VBE BIOS (INT 10h AX=4F00h/4F01h) for all supported banked
 * 256-color and HiColor/TrueColor modes that fit in available memory,
 * sorted in ascending order of resolution and color depth.
 */
void detect_vesa_modes(void)
{
   VbeInfoBlock far *vinfo;
   VbeModeInfo far *minfo;
   struct SREGS sregs;
   uint far *mptr;
   uint xms_kb_avail;
   unsigned long conv_avail;
   int i,j;
   VesaModeDesc tmp;

   vesa_count = 0;
   vinfo = (VbeInfoBlock far *)farmalloc((unsigned long)sizeof(VbeInfoBlock));
   minfo = (VbeModeInfo far *)farmalloc((unsigned long)sizeof(VbeModeInfo));
   if (vinfo == NULL || minfo == NULL) {
      if (vinfo != NULL) farfree(vinfo);
      if (minfo != NULL) farfree(minfo);
      return;
   }

   _fmemset(vinfo,0,sizeof(VbeInfoBlock));
   vinfo->sig[0] = 'V';
   vinfo->sig[1] = 'B';
   vinfo->sig[2] = 'E';
   vinfo->sig[3] = '2';

   segread(&sregs);
   sregs.es = FP_SEG(vinfo);
   regs.x.ax = 0x4F00;
   regs.x.di = FP_OFF(vinfo);
   int86x(0x10,&regs,&regs,&sregs);

   if (regs.x.ax == 0x004F &&
      vinfo->sig[0] == 'V' && vinfo->sig[1] == 'E' &&
      vinfo->sig[2] == 'S' && vinfo->sig[3] == 'A') {

      xms_kb_avail = xms_ready ? xms_free_kb() : 0;
      conv_avail = farcoreleft();

      mptr = vinfo->mode_ptr;
      if (mptr != NULL) {
         for (i = 0; i < 128 && mptr[i] != 0xFFFFU; i++) {
            try_add_vesa_mode(mptr[i],minfo,xms_kb_avail,conv_avail);
         }
      }
      for (i = 0; std_vesa_list[i] != 0xFFFFU; i++) {
         try_add_vesa_mode(std_vesa_list[i],minfo,xms_kb_avail,conv_avail);
      }
   }

   farfree(minfo);
   farfree(vinfo);

   for (i = 0; i < vesa_count-1; i++) {
      for (j = i+1; j < vesa_count; j++) {
         unsigned long pi,pj;
         pi = (unsigned long)vesa_modes[i].w * (unsigned long)vesa_modes[i].h;
         pj = (unsigned long)vesa_modes[j].w * (unsigned long)vesa_modes[j].h;
         if (pi > pj || (pi == pj && vesa_modes[i].bpp > vesa_modes[j].bpp)) {
            tmp = vesa_modes[i];
            vesa_modes[i] = vesa_modes[j];
            vesa_modes[j] = tmp;
         }
      }
   }
}


void try_add_vesa_mode(mode_num,minfo,xms_kb_avail,conv_avail)
uint mode_num;
VbeModeInfo far *minfo;
uint xms_kb_avail;
unsigned long conv_avail;
{
   struct SREGS sregs;
   VesaModeDesc d;
   unsigned long pixels,need_kb,min_pix,ipix;
   int i,min_i;

   mode_num &= 0x3FFFU;
   if (mode_num < 0x100U) return;
   for (i = 0; i < vesa_count; i++) {
      if (vesa_modes[i].mode_num == mode_num) return;
   }

   _fmemset(minfo,0,sizeof(VbeModeInfo));
   segread(&sregs);
   sregs.es = FP_SEG(minfo);
   regs.x.ax = 0x4F01;
   regs.x.cx = mode_num;
   regs.x.di = FP_OFF(minfo);
   int86x(0x10,&regs,&regs,&sregs);
   if (regs.x.ax != 0x004F) return;

   if ((minfo->mode_attr & 0x0019U) != 0x0019U) return;
   if ((minfo->mode_attr & 0x0040U) != 0) return;

   /* Populate standard VESA 1.0/1.1 geometry when extended info bit is clear */
   if ((minfo->mode_attr & 0x0002U) == 0 || minfo->x_res == 0) {
      minfo->num_planes = 1;
      switch (mode_num) {
         case 0x101: minfo->x_res = 640; minfo->y_res = 480;
            minfo->bpp = 8; minfo->mem_model = 4; break;
         case 0x103: minfo->x_res = 800; minfo->y_res = 600;
            minfo->bpp = 8; minfo->mem_model = 4; break;
         case 0x105: minfo->x_res = 1024; minfo->y_res = 768;
            minfo->bpp = 8; minfo->mem_model = 4; break;
         case 0x107: minfo->x_res = 1280; minfo->y_res = 1024;
            minfo->bpp = 8; minfo->mem_model = 4; break;
         case 0x110: minfo->x_res = 640; minfo->y_res = 480;
            minfo->bpp = 15; minfo->mem_model = 6; break;
         case 0x111: minfo->x_res = 640; minfo->y_res = 480;
            minfo->bpp = 16; minfo->mem_model = 6; break;
         case 0x112: minfo->x_res = 640; minfo->y_res = 480;
            minfo->bpp = 24; minfo->mem_model = 6; break;
         case 0x113: minfo->x_res = 800; minfo->y_res = 600;
            minfo->bpp = 15; minfo->mem_model = 6; break;
         case 0x114: minfo->x_res = 800; minfo->y_res = 600;
            minfo->bpp = 16; minfo->mem_model = 6; break;
         case 0x115: minfo->x_res = 800; minfo->y_res = 600;
            minfo->bpp = 24; minfo->mem_model = 6; break;
         case 0x116: minfo->x_res = 1024; minfo->y_res = 768;
            minfo->bpp = 15; minfo->mem_model = 6; break;
         case 0x117: minfo->x_res = 1024; minfo->y_res = 768;
            minfo->bpp = 16; minfo->mem_model = 6; break;
         case 0x118: minfo->x_res = 1024; minfo->y_res = 768;
            minfo->bpp = 24; minfo->mem_model = 6; break;
         case 0x119: minfo->x_res = 1280; minfo->y_res = 1024;
            minfo->bpp = 15; minfo->mem_model = 6; break;
         case 0x11A: minfo->x_res = 1280; minfo->y_res = 1024;
            minfo->bpp = 16; minfo->mem_model = 6; break;
         case 0x11B: minfo->x_res = 1280; minfo->y_res = 1024;
            minfo->bpp = 24; minfo->mem_model = 6; break;
         default:
            return;
      }
   }

   if (minfo->num_planes != 1) return;

   if (minfo->bpp == 8) {
      if (minfo->mem_model != 4) return;
   } else if (minfo->bpp == 15 || minfo->bpp == 16 ||
      minfo->bpp == 24 || minfo->bpp == 32) {
      if (minfo->mem_model != 6 && minfo->mem_model != 4) return;
   } else {
      return;
   }

   if (minfo->x_res < 640U || minfo->y_res < 400U) return;
   if (minfo->x_res > 1920U || minfo->y_res > 1440U) return;

   pixels = (unsigned long)minfo->x_res * (unsigned long)minfo->y_res;
   need_kb = ((pixels + 1025UL) >> 10) * 2UL;
   if ((unsigned long)xms_kb_avail < need_kb) {
      if (pixels > 307200UL) return;
      if ((unsigned long)xms_kb_avail < (need_kb >> 1) &&
         conv_avail < pixels + 32768UL) return;
   }

   d.mode_num = mode_num;
   d.w = minfo->x_res;
   d.h = minfo->y_res;
   d.bpp = minfo->bpp;
   d.bytes_pp = (unsigned char)((minfo->bpp + 7U) >> 3);
   d.pitch = minfo->pitch;
   if (d.pitch == 0) d.pitch = d.w * (uint)d.bytes_pp;
   if (d.pitch > 8192U) return;

   if (minfo->win_gran == 0 || minfo->win_gran >= 64U) {
      d.gran_step = 1;
   } else {
      d.gran_step = 64U / minfo->win_gran;
   }

   if ((minfo->win_a_attr & 0x05U) == 0x05U) {
      d.write_win = 0;
      d.win_seg = (minfo->win_a_seg != 0) ? minfo->win_a_seg : 0xA000U;
   } else if ((minfo->win_b_attr & 0x05U) == 0x05U) {
      d.write_win = 1;
      d.win_seg = (minfo->win_b_seg != 0) ? minfo->win_b_seg : 0xA000U;
   } else {
      return;
   }

   if ((minfo->win_a_attr & 0x03U) == 0x03U) {
      d.read_win = 0;
      d.read_seg = (minfo->win_a_seg != 0) ? minfo->win_a_seg : 0xA000U;
   } else if ((minfo->win_b_attr & 0x03U) == 0x03U) {
      d.read_win = 1;
      d.read_seg = (minfo->win_b_seg != 0) ? minfo->win_b_seg : 0xA000U;
   } else {
      d.read_win = d.write_win;
      d.read_seg = d.win_seg;
   }
   d.dual_win = (unsigned char)(d.read_win != d.write_win);

   d.r_size = minfo->r_size;
   d.r_pos = minfo->r_pos;
   d.g_size = minfo->g_size;
   d.g_pos = minfo->g_pos;
   d.b_size = minfo->b_size;
   d.b_pos = minfo->b_pos;
   if (d.bpp == 15 && d.r_size == 0) {
      d.r_size = 5; d.r_pos = 10;
      d.g_size = 5; d.g_pos = 5;
      d.b_size = 5; d.b_pos = 0;
   } else if (d.bpp == 16 && d.r_size == 0) {
      d.r_size = 5; d.r_pos = 11;
      d.g_size = 6; d.g_pos = 5;
      d.b_size = 5; d.b_pos = 0;
   } else if ((d.bpp == 24 || d.bpp == 32) && d.r_size == 0) {
      d.r_size = 8; d.r_pos = 16;
      d.g_size = 8; d.g_pos = 8;
      d.b_size = 8; d.b_pos = 0;
   }

   if (vesa_count < MAX_VESA_MODES) {
      vesa_modes[vesa_count++] = d;
   } else {
      min_i = 0;
      min_pix = (unsigned long)vesa_modes[0].w * (unsigned long)vesa_modes[0].h;
      for (i = 1; i < MAX_VESA_MODES; i++) {
         ipix = (unsigned long)vesa_modes[i].w * (unsigned long)vesa_modes[i].h;
         if (ipix < min_pix ||
            (ipix == min_pix && vesa_modes[i].bpp < vesa_modes[min_i].bpp)) {
            min_i = i;
            min_pix = ipix;
         }
      }
      if (pixels > min_pix ||
         (pixels == min_pix && d.bpp > vesa_modes[min_i].bpp)) {
         vesa_modes[min_i] = d;
      }
   }
}


char *bpp_label(bpp)
int bpp;
{
   if (bpp == 8) return("256-color");
   if (bpp == 15) return("32K-color");
   if (bpp == 16) return("64K-color");
   if (bpp == 24) return("16.7M-color (24-bit)");
   if (bpp == 32) return("16.7M-color (32-bit)");
   return("color");
}


/*
 * Select display mode automatically (default when -m is not given), or
 * display an interactive menu of available modes with auto-detect listed
 * first when -m is specified on the command line.
 */
void select_video_mode(show_menu)
int show_menu;
{
   char line[32],extra;
   int i,choice,best_legacy,picked;

   best_legacy = detect_legacy_adapter();

   if (!show_menu) {
      if (vesa_count > 0) {
         vesa_idx = vesa_count - 1;
         color = 4;
         printf("Display mode: VESA %ux%u %s (0x%03X)\n",
            vesa_modes[vesa_idx].w,vesa_modes[vesa_idx].h,
            bpp_label((int)vesa_modes[vesa_idx].bpp),
            vesa_modes[vesa_idx].mode_num);
      } else {
         color = best_legacy;
         printf("Display mode: %s\n",legacy_label(color));
      }
      return;
   }

   printf("Available graphics modes:\n");
   if (vesa_count > 0) {
      printf("  0) Auto-detect best mode (VESA %ux%u %s)\n",
         vesa_modes[vesa_count-1].w,vesa_modes[vesa_count-1].h,
         bpp_label((int)vesa_modes[vesa_count-1].bpp));
   } else {
      printf("  0) Auto-detect best mode (%s)\n",legacy_label(best_legacy));
   }
   printf("  h) Hercules  720x348   monochrome\n");
   if (best_legacy >= 1 || vesa_count > 0) {
      printf("  c) CGA       320x200   4-color\n");
   }
   if (best_legacy >= 2 || vesa_count > 0) {
      printf("  e) EGA       640x350   16-color\n");
   }
   if (best_legacy >= 3 || vesa_count > 0) {
      printf("  v) VGA       640x480   16-color\n");
   }
   for (i = 0; i < vesa_count; i++) {
      printf(" %2d) VESA      %4ux%-4u %-20s (0x%03X)\n",
         i+1,vesa_modes[i].w,vesa_modes[i].h,
         bpp_label((int)vesa_modes[i].bpp),vesa_modes[i].mode_num);
   }

   picked = FALSE;
   while (!picked) {
      printf("Select mode [Enter=0]: ");
      if (fgets(line,sizeof(line),stdin) == NULL) quit_program(0);
      time(&last_input_time);
      if (line[0] == CTRL_C) quit_program(0);

      if (line[0] == '\n' || line[0] == '\r' || line[0] == '\0' ||
         ((line[0] == 'a' || line[0] == 'A') &&
         (line[1] == '\n' || line[1] == '\r' || line[1] == '\0'))) {
         if (vesa_count > 0) {
            vesa_idx = vesa_count - 1;
            color = 4;
         } else {
            color = best_legacy;
         }
         picked = TRUE;
      } else if ((line[0] == 'h' || line[0] == 'H') &&
         (line[1] == '\n' || line[1] == '\r' || line[1] == '\0')) {
         color = 0;
         picked = TRUE;
      } else if ((best_legacy >= 1 || vesa_count > 0) &&
         (line[0] == 'c' || line[0] == 'C') &&
         (line[1] == '\n' || line[1] == '\r' || line[1] == '\0')) {
         color = 1;
         picked = TRUE;
      } else if ((best_legacy >= 2 || vesa_count > 0) &&
         (line[0] == 'e' || line[0] == 'E') &&
         (line[1] == '\n' || line[1] == '\r' || line[1] == '\0')) {
         color = 2;
         picked = TRUE;
      } else if ((best_legacy >= 3 || vesa_count > 0) &&
         (line[0] == 'v' || line[0] == 'V') &&
         (line[1] == '\n' || line[1] == '\r' || line[1] == '\0')) {
         color = 3;
         picked = TRUE;
      } else if (sscanf(line,"%d %c",&choice,&extra) == 1) {
         if (choice == 0) {
            if (vesa_count > 0) {
               vesa_idx = vesa_count - 1;
               color = 4;
            } else {
               color = best_legacy;
            }
            picked = TRUE;
         } else if (choice >= 1 && choice <= vesa_count) {
            vesa_idx = choice - 1;
            color = 4;
            picked = TRUE;
         }
      }

      if (!picked) {
         printf("Invalid selection.\n");
      }
   }

   if (color == 4) {
      printf("Display mode: VESA %ux%u %s (0x%03X)\n",
         vesa_modes[vesa_idx].w,vesa_modes[vesa_idx].h,
         bpp_label((int)vesa_modes[vesa_idx].bpp),
         vesa_modes[vesa_idx].mode_num);
   } else {
      printf("Display mode: %s\n",legacy_label(color));
   }
}


int enter_vesa_mode(start_idx)
int start_idx;
{
   int idx;

   for (idx = start_idx; idx >= 0; idx--) {
      regs.x.ax = 0x4F02;
      regs.x.bx = vesa_modes[idx].mode_num & 0x3FFFU;
      int86(0x10,&regs,&regs);
      if (regs.x.ax == 0x004F) {
         vesa_idx = idx;
         vesa_cur = vesa_modes[idx];
         screen_w = (int)vesa_cur.w;
         screen_h = (int)vesa_cur.h;
         vesa_cur_bank = 0xFFFFU;
         return(TRUE);
      }
   }
   return(FALSE);
}


unsigned long pack_truecolor(r,g,b)
uint r,g,b;
{
   unsigned long pr,pg,pb;

   pr = ((unsigned long)(r >> (8U - vesa_cur.r_size))) << vesa_cur.r_pos;
   pg = ((unsigned long)(g >> (8U - vesa_cur.g_size))) << vesa_cur.g_pos;
   pb = ((unsigned long)(b >> (8U - vesa_cur.b_size))) << vesa_cur.b_pos;
   return(pr | pg | pb);
}


void vesa_init_pal(void)
{
   static unsigned char stops[6][3] = {
      {  8,  14,  96 },
      { 28, 148, 238 },
      {236, 250, 255 },
      {255, 176,  16 },
      {188,  26,  12 },
      { 78,  10, 124 }
   };
   int i,pos,seg,nseg,r,g,b;
   double ft,s;

   pal_r[0] = 0;
   pal_g[0] = 0;
   pal_b[0] = 0;
   tc_lut[0] = 0UL;

   for (i = 1; i < 256; i++) {
      pos = (i - 1) % GRAD_CYCLE;
      ft = ((double)pos / (double)GRAD_CYCLE) * 6.0;
      seg = (int)ft;
      if (seg > 5) seg = 5;
      nseg = (seg + 1) % 6;
      s = ft - (double)seg;
      s = s * s * (3.0 - 2.0 * s);

      r = (int)((double)stops[seg][0] +
         s * (double)((int)stops[nseg][0] - (int)stops[seg][0]) + 0.5);
      g = (int)((double)stops[seg][1] +
         s * (double)((int)stops[nseg][1] - (int)stops[seg][1]) + 0.5);
      b = (int)((double)stops[seg][2] +
         s * (double)((int)stops[nseg][2] - (int)stops[seg][2]) + 0.5);

      if (r < 0) r = 0; else if (r > 255) r = 255;
      if (g < 0) g = 0; else if (g > 255) g = 255;
      if (b < 0) b = 0; else if (b > 255) b = 255;

      pal_r[i] = (unsigned char)r;
      pal_g[i] = (unsigned char)g;
      pal_b[i] = (unsigned char)b;
      if (vesa_cur.bpp > 8) {
         tc_lut[i] = pack_truecolor((uint)r,(uint)g,(uint)b);
      }
   }

   vesa_load_dac();
}


void vesa_load_dac(void)
{
   int i;

   if (vesa_cur.bpp == 8) {
      outp(0x3C8,0);
      for (i = 0; i < 256; i++) {
         outp(0x3C9,pal_r[i] >> 2);
         outp(0x3C9,pal_g[i] >> 2);
         outp(0x3C9,pal_b[i] >> 2);
      }
   }
}


void vesa_blit_disp(void)
{
   int r;
   uint even_w,row_bytes;
   unsigned long vram_off;
   XmsMove emm;

   row_bytes = (uint)screen_w * (uint)vesa_cur.bytes_pp;
   even_w = (uint)((screen_w + 1) & ~1);
   for (r = 0; r < screen_h; r++) {
      if (xms_active) {
         emm.length = (unsigned long)even_w;
         emm.src_handle = xms_disp;
         emm.src_offset = (unsigned long)r * (unsigned long)screen_w;
         emm.dst_handle = 0;
         emm.dst_offset = (unsigned long)vesa_idx_row;
         xms_move(&emm);
         vesa_format_pixels(vesa_idx_row,vesa_scan_buf,screen_w);
      } else {
         vesa_format_pixels(
            fb_plane[r / 96] + (uint)(r % 96) * 640U,
            vesa_scan_buf,screen_w);
      }
      vram_off = (unsigned long)r * (unsigned long)vesa_cur.pitch;
      vesa_write_bytes(vram_off,vesa_scan_buf,row_bytes);
   }
}


void vesa_set_bank(bank)
uint bank;
{
   uint gran_pos;

   if (bank == vesa_cur_bank) return;
   vesa_cur_bank = bank;
   gran_pos = bank * vesa_cur.gran_step;

   regs.x.ax = 0x4F05;
   regs.x.bx = (uint)vesa_cur.write_win;
   regs.x.dx = gran_pos;
   int86(0x10,&regs,&regs);

   if (vesa_cur.dual_win) {
      regs.x.ax = 0x4F05;
      regs.x.bx = (uint)vesa_cur.read_win;
      regs.x.dx = gran_pos;
      int86(0x10,&regs,&regs);
   }
}


void vesa_write_bytes(vram_off,src,len)
unsigned long vram_off;
unsigned char far *src;
uint len;
{
   uint bank,win_off,chunk;
   unsigned long rem;

   while (len > 0) {
      bank = (uint)(vram_off >> 16);
      win_off = (uint)(vram_off & 0xFFFFUL);
      vesa_set_bank(bank);
      rem = 0x10000UL - (unsigned long)win_off;
      chunk = (rem < (unsigned long)len) ? (uint)rem : len;
      _fmemcpy(MK_FP(vesa_cur.win_seg,win_off),src,chunk);
      src += chunk;
      vram_off += (unsigned long)chunk;
      len -= chunk;
   }
}


void vesa_xor_span(vram_off,byte_len)
unsigned long vram_off;
uint byte_len;
{
   uint bank,win_off,chunk,i;
   unsigned long rem;
   unsigned char far *wptr;
   unsigned char far *rptr;
   unsigned char xmask;

   while (byte_len > 0) {
      bank = (uint)(vram_off >> 16);
      win_off = (uint)(vram_off & 0xFFFFUL);
      vesa_set_bank(bank);
      rem = 0x10000UL - (unsigned long)win_off;
      chunk = (rem < (unsigned long)byte_len) ? (uint)rem : byte_len;
      wptr = (unsigned char far *)MK_FP(vesa_cur.win_seg,win_off);
      rptr = (unsigned char far *)MK_FP(vesa_cur.read_seg,win_off);
      for (i = 0; i < chunk; i++) {
         if (vesa_cur.bpp == 15 && ((win_off + i) & 1U)) {
            xmask = 0x7FU;
         } else {
            xmask = 0xFFU;
         }
         wptr[i] = (unsigned char)(rptr[i] ^ xmask);
      }
      vram_off += (unsigned long)chunk;
      byte_len -= chunk;
   }
}


void vesa_format_pixels(idx_src,raw_dst,count)
unsigned char far *idx_src;
unsigned char far *raw_dst;
int count;
{
   int i;
   uint far *wptr;
   unsigned long far *dptr;
   unsigned long val;

   if (vesa_cur.bpp == 8) {
      _fmemcpy(raw_dst,idx_src,(uint)count);
   } else if (vesa_cur.bpp == 15 || vesa_cur.bpp == 16) {
      wptr = (uint far *)raw_dst;
      for (i = 0; i < count; i++) {
         *wptr++ = (uint)tc_lut[idx_src[i]];
      }
   } else if (vesa_cur.bpp == 24) {
      for (i = 0; i < count; i++) {
         val = tc_lut[idx_src[i]];
         *raw_dst++ = (unsigned char)(val & 0xFFUL);
         *raw_dst++ = (unsigned char)((val >> 8) & 0xFFUL);
         *raw_dst++ = (unsigned char)((val >> 16) & 0xFFUL);
      }
   } else {
      dptr = (unsigned long far *)raw_dst;
      for (i = 0; i < count; i++) {
         *dptr++ = tc_lut[idx_src[i]];
      }
   }
}


void first_frame_vect(x,y,w,line)
int x,y,w;
char *line;
{
   if (color == 4) {
      fb_vesa_put(xms_disp,x,y,w,line);
      if (!screen_blanked) {
         vesa_vram_vect(x,y,w,line);
      }
   } else {
      (*fb_vect)(x,y,w,line);
      if (!screen_blanked) {
         (*scr_vect)(x,y,w,line);
      }
   }
}


void vesa_vram_vect(x,y,w,line)
int x,y,w;
char *line;
{
   int r;
   unsigned long vram_off;

   r = (screen_h - 1) - y;
   vram_off = (unsigned long)r * (unsigned long)vesa_cur.pitch +
      (unsigned long)x * (unsigned long)vesa_cur.bytes_pp;
   vesa_format_pixels((unsigned char far *)line,vesa_scan_buf,w);
   vesa_write_bytes(vram_off,vesa_scan_buf,(uint)w * (uint)vesa_cur.bytes_pp);
}


void vesa_scr_vect(x,y,w,line)
int x,y,w;
char *line;
{
   fb_vesa_put(xms_disp,x,y,w,line);
   if (!screen_blanked) {
      vesa_vram_vect(x,y,w,line);
   }
}


void fb_vesa_vect(x,y,w,line)
int x,y,w;
char *line;
{
   fb_vesa_put(xms_work,x,y,w,line);
}


void fb_vesa_put(handle,x,y,w,line)
uint handle;
int x,y,w;
char *line;
{
   int r,chunk,pos;
   unsigned long off;
   unsigned char tmp[MAXPIX + 2];
   XmsMove emm;

   r = (screen_h - 1) - y;
   if (xms_active) {
      off = (unsigned long)r * (unsigned long)screen_w + (unsigned long)x;
      if ((w & 1) == 0) {
         emm.length = (unsigned long)w;
         emm.src_handle = 0;
         emm.src_offset = (unsigned long)(void far *)line;
         emm.dst_handle = handle;
         emm.dst_offset = off;
         xms_move(&emm);
      } else {
         pos = 0;
         while (pos < w) {
            chunk = (w - pos > MAXPIX) ? MAXPIX : (w - pos);
            memcpy(tmp,line + pos,(uint)chunk);
            if (chunk & 1) {
               emm.length = 2UL;
               emm.src_handle = handle;
               emm.src_offset = off + (unsigned long)(chunk - 1);
               emm.dst_handle = 0;
               emm.dst_offset = (unsigned long)(void far *)(tmp + chunk - 1);
               xms_move(&emm);
               tmp[chunk - 1] = (unsigned char)line[pos + chunk - 1];
               chunk++;
            }
            emm.length = (unsigned long)chunk;
            emm.src_handle = 0;
            emm.src_offset = (unsigned long)(void far *)tmp;
            emm.dst_handle = handle;
            emm.dst_offset = off;
            xms_move(&emm);
            off += (unsigned long)chunk;
            pos += chunk;
         }
      }
   } else {
      _fmemcpy(fb_plane[r / 96] + (uint)(r % 96) * 640U + (uint)x,
         (void far *)line,(uint)w);
   }
}


void fb_vesa_get_span(x,y,w,dst)
int x,y,w;
unsigned char far *dst;
{
   int r;
   uint even_w;
   unsigned long off;
   XmsMove emm;

   r = (screen_h - 1) - y;
   if (xms_active) {
      off = (unsigned long)r * (unsigned long)screen_w + (unsigned long)x;
      even_w = (uint)((w + 1) & ~1);
      emm.length = (unsigned long)even_w;
      emm.src_handle = xms_disp;
      emm.src_offset = off;
      emm.dst_handle = 0;
      emm.dst_offset = (unsigned long)dst;
      xms_move(&emm);
   } else {
      _fmemcpy(dst,fb_plane[r / 96] + (uint)(r % 96) * 640U + (uint)x,(uint)w);
   }
}


void vesa_rect(r1,c1,r2,c2,col)
uint r1,c1,r2,c2,col;
{
   uint r,span_bytes;
   unsigned long vram_off;

   if (r2 <= r1 || c2 <= c1) return;
   span_bytes = (c2 - c1) * (uint)vesa_cur.bytes_pp;

   if (col & 0x80U) {
      for (r = r1; r < r2; r++) {
         vram_off = (unsigned long)r * (unsigned long)vesa_cur.pitch +
            (unsigned long)c1 * (unsigned long)vesa_cur.bytes_pp;
         vesa_xor_span(vram_off,span_bytes);
      }
   } else {
      _fmemset(vesa_scan_buf,(int)(col & 0xFFU),span_bytes);
      for (r = r1; r < r2; r++) {
         vram_off = (unsigned long)r * (unsigned long)vesa_cur.pitch +
            (unsigned long)c1 * (unsigned long)vesa_cur.bytes_pp;
         vesa_write_bytes(vram_off,vesa_scan_buf,span_bytes);
      }
   }
}


#define MAXROWS 350
#define MAXCOLS 640
#define COLBYTES MAXCOLS/8
#define GRAFOUT(index,value) {outp(0x3Ce,index); outp(0x3Cf,value);}
#define SEQOUT(index,value)  {outp(0x3C4,index); outp(0x3C5,value);}


void init_fbuf(void)
{
   int p;
   unsigned long pixels;

   if (color == 4) {
      vesa_scan_buf = (unsigned char far *)farmalloc(
         (unsigned long)vesa_cur.pitch + 16UL);
      vesa_idx_row = (unsigned char far *)farmalloc(
         (unsigned long)screen_w + 16UL);
      if (vesa_scan_buf == NULL || vesa_idx_row == NULL ||
         FP_SEG(vesa_scan_buf) + ((vesa_cur.pitch + 47U) >> 4) > 0xa000U ||
         FP_SEG(vesa_idx_row) + (((uint)screen_w + 47U) >> 4) > 0xa000U) {
         restore_hardware();
         printf(" -- insufficient memory for VESA line buffers\n");
         quit_program(1);
      }

      pixels = (unsigned long)screen_w * (unsigned long)screen_h;
      xms_kb = (uint)((pixels + 1025UL) >> 10);
      if (xms_ready && xms_free_kb() >= xms_kb) {
         xms_disp = xms_alloc(xms_kb);
         if (xms_disp != 0) {
            xms_active = TRUE;
            if (xms_free_kb() >= xms_kb) {
               xms_work = xms_alloc(xms_kb);
            }
            if (xms_work != 0) {
               xms_double = TRUE;
            } else {
               xms_work = xms_disp;
               xms_double = FALSE;
            }
            clear_fbuf();
            if (xms_double) {
               uint tmp_h = xms_work;
               xms_work = xms_disp;
               clear_fbuf();
               xms_work = tmp_h;
            }
            return;
         }
      }

      if (screen_w == 640 && screen_h == 480) {
         xms_active = FALSE;
         fb_planes = 5;
         fb_plane_size = 61440U;
         for (p = 0; p < fb_planes; p++) {
            fb_plane[p] = (unsigned char far *)farmalloc(
               (unsigned long)fb_plane_size);
            if (fb_plane[p] == NULL ||
               FP_SEG(fb_plane[p]) + ((fb_plane_size + 31U) >> 4) > 0xa000U) {
               restore_hardware();
               printf(" -- insufficient memory for frame buffer\n");
               quit_program(1);
            }
            _fmemset(fb_plane[p],0,fb_plane_size);
         }
         return;
      }

      restore_hardware();
      printf(" -- XMS extended memory (HIMEM.SYS) required for %dx%d\n",
         screen_w,screen_h);
      quit_program(1);
   }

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

   pixels = (unsigned long)fb_planes * (unsigned long)fb_plane_size;
   xms_kb = (uint)((pixels + 1025UL) >> 10);
   if (xms_ready && xms_free_kb() >= xms_kb) {
      xms_disp = xms_alloc(xms_kb);
      if (xms_disp != 0) {
         save_legacy_disp();
      }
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

   if (vesa_scan_buf != NULL) {
      farfree(vesa_scan_buf);
      vesa_scan_buf = NULL;
   }
   if (vesa_idx_row != NULL) {
      farfree(vesa_idx_row);
      vesa_idx_row = NULL;
   }
   if (xms_disp != 0) {
      if (xms_double && xms_work != 0 && xms_work != xms_disp) {
         xms_free(xms_work);
      }
      xms_free(xms_disp);
      xms_disp = 0;
      xms_work = 0;
      xms_active = FALSE;
      xms_double = FALSE;
   }
}


void clear_fbuf(void)
{
   int p,r;
   uint even_w;
   XmsMove emm;

   if (color == 4) {
      if (xms_active) {
         even_w = (uint)((screen_w + 1) & ~1);
         _fmemset(vesa_idx_row,0,even_w);
         emm.length = (unsigned long)even_w;
         emm.src_handle = 0;
         emm.src_offset = (unsigned long)vesa_idx_row;
         emm.dst_handle = xms_work;
         for (r = 0; r < screen_h; r++) {
            emm.dst_offset = (unsigned long)r * (unsigned long)screen_w;
            xms_move(&emm);
         }
      } else {
         for (p = 0; p < fb_planes; p++) {
            _fmemset(fb_plane[p],0,fb_plane_size);
         }
      }
      return;
   }

   for (p = 0; p < fb_planes; p++) {
      _fmemset(fb_plane[p],0,fb_plane_size);
   }
}


void save_legacy_disp(void)
{
   int p;
   XmsMove emm;

   if (color == 4 || xms_disp == 0) return;
   for (p = 0; p < fb_planes; p++) {
      emm.length = (unsigned long)fb_plane_size;
      emm.src_handle = 0;
      emm.src_offset = (unsigned long)fb_plane[p];
      emm.dst_handle = xms_disp;
      emm.dst_offset = (unsigned long)p * (unsigned long)fb_plane_size;
      xms_move(&emm);
   }
}


void load_legacy_disp(void)
{
   int p;
   XmsMove emm;

   if (color == 4 || xms_disp == 0) return;
   for (p = 0; p < fb_planes; p++) {
      emm.length = (unsigned long)fb_plane_size;
      emm.src_handle = xms_disp;
      emm.src_offset = (unsigned long)p * (unsigned long)fb_plane_size;
      emm.dst_handle = 0;
      emm.dst_offset = (unsigned long)fb_plane[p];
      xms_move(&emm);
   }
}


void blit_legacy_disp(void)
{
   int p;
   uint pos,chunk;
   unsigned char far *vram_base;
   unsigned char tmp[512];
   XmsMove emm;

   if (in_offscreen && xms_disp != 0) {
      if (color == 0) {
         vram_base = (unsigned char far *)0xb0000000L;
      } else if (color == 1) {
         vram_base = (unsigned char far *)0xb8000000L;
      } else {
         vram_base = (unsigned char far *)0xa0000000L;
         GRAFOUT(0,0);
         GRAFOUT(1,0);
         GRAFOUT(3,0);
         GRAFOUT(5,0);
         GRAFOUT(8,0xff);
      }
      for (p = 0; p < fb_planes; p++) {
         if (color >= 2) {
            SEQOUT(2,1 << p);
         }
         pos = 0;
         while (pos < fb_plane_size) {
            chunk = (fb_plane_size - pos > 512U) ? 512U : (fb_plane_size - pos);
            emm.length = (unsigned long)chunk;
            emm.src_handle = xms_disp;
            emm.src_offset = (unsigned long)p * (unsigned long)fb_plane_size +
               (unsigned long)pos;
            emm.dst_handle = 0;
            emm.dst_offset = (unsigned long)(void far *)tmp;
            xms_move(&emm);
            _fmemcpy(vram_base + pos,(void far *)tmp,chunk);
            pos += chunk;
         }
      }
      if (color >= 2) {
         SEQOUT(2,0x0f);
      }
      return;
   }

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


void swap_fbuf(void)
{
   uint tmp_h;

   box_visible = FALSE;
   if (color == 4) {
      if (xms_active && xms_double) {
         tmp_h = xms_disp;
         xms_disp = xms_work;
         xms_work = tmp_h;
      }
      if (!screen_blanked) {
         vesa_blit_disp();
      }
      return;
   }

   save_legacy_disp();
   if (!screen_blanked) {
      blit_legacy_disp();
   }
}


void vram_to_fbuf(void)
{
   int p,r,col,bi,bpp_bytes;
   uint bank,win_off,chunk,rem_len,acc;
   unsigned long vram_off,rem;
   unsigned char far *px;

   if (color == 4) {
      if (xms_active && xms_double) return;
      if (screen_blanked) return;
      bpp_bytes = (int)vesa_cur.bytes_pp;
      for (r = 0; r < screen_h; r++) {
         vram_off = (unsigned long)r * (unsigned long)vesa_cur.pitch;
         rem_len = (uint)screen_w * (uint)bpp_bytes;
         p = 0;
         while (rem_len > 0) {
            bank = (uint)(vram_off >> 16);
            win_off = (uint)(vram_off & 0xFFFFUL);
            vesa_set_bank(bank);
            rem = 0x10000UL - (unsigned long)win_off;
            chunk = (rem < (unsigned long)rem_len) ? (uint)rem : rem_len;
            _fmemcpy(vesa_scan_buf + p,
               MK_FP(vesa_cur.read_seg,win_off),chunk);
            vram_off += (unsigned long)chunk;
            p += (int)chunk;
            rem_len -= chunk;
         }
         if (vesa_cur.bpp == 8) {
            _fmemcpy(vesa_idx_row,vesa_scan_buf,(uint)screen_w);
         } else {
            px = vesa_scan_buf;
            for (col = 0; col < screen_w; col++) {
               acc = 0;
               for (bi = 0; bi < bpp_bytes; bi++) {
                  acc = acc * 7U + (uint)px[bi];
               }
               vesa_idx_row[col] = (acc == 0) ? 0 :
                  (unsigned char)(1U + (acc % GRAD_CYCLE));
               px += bpp_bytes;
            }
         }
         if (xms_active) {
            XmsMove emm;
            emm.length = (unsigned long)((screen_w + 1) & ~1);
            emm.src_handle = 0;
            emm.src_offset = (unsigned long)vesa_idx_row;
            emm.dst_handle = xms_disp;
            emm.dst_offset = (unsigned long)r * (unsigned long)screen_w;
            xms_move(&emm);
         } else {
            _fmemcpy(fb_plane[r / 96] + (uint)(r % 96) * 640U,
               vesa_idx_row,(uint)screen_w);
         }
      }
      return;
   }

   if (xms_disp != 0) {
      load_legacy_disp();
      return;
   }
   if (screen_blanked) return;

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
   unsigned char mask, pair[2];

   if (color == 4) {
      fb_vesa_get_span(x,y,1,(unsigned char far *)pair);
      return((int)pair[0]);
   }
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

void paint_box(x1,y1,x2,y2)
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


void draw_box(x1,y1,x2,y2)
int x1,y1,x2,y2;
{
   box_visible = !box_visible;
   box_x1 = x1;
   box_y1 = y1;
   box_x2 = x2;
   box_y2 = y2;
   if (!screen_blanked) {
      paint_box(x1,y1,x2,y2);
   }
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
   box_visible = FALSE;
   if (!screen_blanked) {
      (*rect)(0,0,screen_h,screen_w,0);
   }
}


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
