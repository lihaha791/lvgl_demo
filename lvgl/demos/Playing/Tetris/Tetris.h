/**
 * @file Triple_Tetris.h
 *
 */

#ifndef TRIPLE_TETRIS_H
#define TRIPLE_TETRIS_H

#ifdef __cplusplus
extern "C" {
#endif

/*********************
 *      INCLUDES
 *********************/
#include "../Playing.h"

#if LV_USE_DEMO_Playing && LV_DEMO_Playing_Tetris

#include <string.h> // 用于memset初始化数组
#include <stdlib.h>

/*********************
 *      DEFINES
 *********************/

// #define BLOCK_SIZE 16                    // 单个方块/格子的像素尺寸（16px适配多数小屏）
// #define GAME_COL 30                      // 游戏区列数（标准俄罗斯方块10列）
// #define GAME_ROW 49                      // 游戏区行数（标准俄罗斯方块20行）
#define BLOCK_SIZE 38                    // 单个方块/格子的像素尺寸（16px适配多数小屏）
#define GAME_COL 15                      // 游戏区列数（标准俄罗斯方块10列）
#define GAME_ROW 20                      // 游戏区行数（标准俄罗斯方块20行）
#define CANVAS_W (GAME_COL * BLOCK_SIZE) // 游戏区画布宽度
#define CANVAS_H (GAME_ROW * BLOCK_SIZE) // 游戏区画布高度
/**********************
 *      TYPEDEFS
 **********************/

typedef struct // 核心数据结构（管理游戏方块状态，全局定义，方便游戏循环调用）
{
  lv_obj_t *canvas;                      // 关联游戏主画布（来自上一步game_canvas_init的返回值）
  lv_obj_t *canvas2;
  uint8_t stack_map[GAME_ROW][GAME_COL]; // 堆积方块地图：0=空，非0=对应颜色索引
  uint8_t curr_block_shape[4][4];        // 当前下落方块形状（4x4数组足够容纳所有标准形状）
  uint8_t curr_block_color;              // 当前方块颜色索引
  uint8_t curr_block_shape2[4][4];        // 下个下落方块形状（4x4数组足够容纳所有标准形状）
  uint8_t curr_block_color2;              // 下个方块颜色索引
  int8_t curr_block_x;                   // 当前方块左上角在游戏区的列坐标（0~GAME_COL-4）
  int8_t curr_block_y;                   // 当前方块左上角在游戏区的行坐标（0~GAME_ROW-4）
} GameBlock_t;

typedef struct // 分数管理（可扩展等级，与分数挂钩）
{
  lv_obj_t *score_label; // 关联LVGL分数显示标签（需提前创建）
  uint32_t score;        // 当前总分数
  uint8_t level;         // 当前等级（可选，等级越高下落越快）
} GameScore_t;

typedef enum  // 游戏状态
{
  GAME_STATE_RUNNING,  // 游戏运行中（正常响应操作）
  GAME_STATE_GAME_OVER // 游戏结束（暂停所有操作）
} GameState_t;

/**********************
 * GLOBAL PROTOTYPES
 **********************/

void canvas_draw_line(lv_obj_t *canvas);
lv_obj_t *game_score_label_create(lv_obj_t * obj);

int Playing_Tetris_init(void);
void game_trigger_over(void);


/**********************
 *      MACROS
 **********************/
#endif //LV_DEMO_Playing_Triple_Tetris


#ifdef __cplusplus
} /* extern "C" */
#endif

#endif /**/
