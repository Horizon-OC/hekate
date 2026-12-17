/**
 * @file lv_draw_vbasic.h
 *
 */

#ifndef LV_DRAW_VBASIC_H
#define LV_DRAW_VBASIC_H

#ifdef __cplusplus
extern "C" {
#endif

/*********************
 *      INCLUDES
 *********************/
#ifdef LV_CONF_INCLUDE_SIMPLE
#include "lv_conf.h"
#else
#include "../../lv_conf.h"
#endif

#if LV_VDB_SIZE != 0

#include "../lv_misc/lv_color.h"
#include "../lv_misc/lv_area.h"
#include "../lv_misc/lv_font.h"

/*********************
 *      DEFINES
 *********************/

/**********************
 *      TYPEDEFS
 **********************/

/**********************
 * GLOBAL PROTOTYPES
 **********************/

void lv_vpx(lv_coord_t x, lv_coord_t y, const lv_area_t * mask_p, lv_color_t color, lv_opa_t opa);
void lv_draw_set_service_cb(void (*callback)(void));
/**
 * Fill an area in the Virtual Display Buffer
 * @param cords_p coordinates of the area to fill
 * @param mask_p fill only o this mask
 * @param color fill color
 * @param opa opacity of the area (0..255)
 */
void lv_vfill(const lv_area_t * cords_p, const lv_area_t * mask_p,
              lv_color_t color, lv_opa_t opa);

/**
 * Draw a letter in the Virtual Display Buffer
 * @param pos_p left-top coordinate of the latter
 * @param mask_p the letter will be drawn only on this area
 * @param font_p pointer to font
 * @param letter a letter to draw
 * @param color color of letter
 * @param opa opacity of letter (0..255)
 */
void lv_vletter(const lv_point_t * pos_p, const lv_area_t * mask_p,
                const lv_font_t * font_p, uint32_t letter,
                lv_color_t color, lv_opa_t opa);

/**
 * Draw a color map to the display (image)
 * @param cords_p coordinates the color map
 * @param mask_p the map will drawn only on this area  (truncated to VDB area)
 * @param map_p pointer to a lv_color_t array
 * @param opa opacity of the map
 * @param chroma_keyed true: enable transparency of LV_IMG_LV_COLOR_TRANSP color pixels
 * @param alpha_byte true: extra alpha byte is inserted for every pixel
 * @param recolor mix the pixels with this color
 * @param recolor_opa the intense of recoloring
 */
void lv_vmap(const lv_area_t * cords_p, const lv_area_t * mask_p,
             const uint8_t * map_p, lv_opa_t opa, bool chroma_key, bool alpha_byte,
             lv_color_t recolor, lv_opa_t recolor_opa);

void lv_vmap_set_punch(const void * map_p);

/* A renderer that takes over from the software one while it is set.
 * opa is already clamped, and the VDB's contents are not valid. */
typedef struct {
    void (*px)(lv_coord_t x, lv_coord_t y, const lv_area_t * mask, lv_color_t color, lv_opa_t opa);
    void (*fill)(const lv_area_t * coords, const lv_area_t * mask, lv_color_t color, lv_opa_t opa);
    void (*letter)(const lv_point_t * pos, const lv_area_t * mask, const lv_font_t * font, uint32_t letter,
                   lv_color_t color, lv_opa_t opa);
    void (*map)(const lv_area_t * coords, const lv_area_t * mask, const uint8_t * map, lv_opa_t opa,
                uint32_t chroma_key, uint32_t alpha_byte, lv_color_t recolor, lv_opa_t recolor_opa, uint32_t punch);
    /* Replaces w pixels of a row. NULL clears them. */
    void (*store)(lv_coord_t x, lv_coord_t y, lv_coord_t w, const lv_color_t * src);
    /* Makes the VDB's contents valid in area, which must be inside of it. */
    void (*read)(const lv_area_t * area);
} lv_draw_hw_t;

extern const lv_draw_hw_t * lv_draw_hw;

/**********************
 *      MACROS
 **********************/

#endif  /*LV_VDB_SIZE != 0*/

#ifdef __cplusplus
} /* extern "C" */
#endif

#endif  /*LV_DRAW_RBASIC_H*/
