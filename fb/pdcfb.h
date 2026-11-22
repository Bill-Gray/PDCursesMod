struct video_info
{
   void *framebuf;
   unsigned xres, yres, bits_per_pixel;
   unsigned line_length;
   unsigned smem_len;
};

#ifdef HAVE_MOUSE
extern int PDC_mouse_x, PDC_mouse_y;
#endif

int PDC_dimmed_index( const int idx);

/* The DRM port always has 32 bits per pixel.  The framebuffer port
can have 1,  8,  16,  24,  or 32 bits per pixel... possibly four,  for
old VGA displays.  The only displays available to me have been 32-bit
and 8-bit;  I can't test anything else.

   In theory,  you could build a framebuffer version and omit bit depths
you don't plan to use.  But it won't reduce the code size by much. */

#ifdef USE_DRM
   #define BITS_PER_PIXEL_32_SUPPORTED
#else
   #define BITS_PER_PIXEL_32_SUPPORTED
   #define BITS_PER_PIXEL_8_SUPPORTED
#endif
