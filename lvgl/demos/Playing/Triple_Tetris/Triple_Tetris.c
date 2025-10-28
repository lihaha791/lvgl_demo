/**
 * @file Triple_Tetris.c
 *
 */

/*********************
 *      INCLUDES
 *********************/
#include "Triple_Tetris.h"

#if LV_USE_DEMO_Playing && LV_DEMO_Playing_Triple_Tetris

static lv_color_t game_canvas_buf[CANVAS_W * CANVAS_H]; // 画布缓存
static GameBlock_t g_game_block;                        // 游戏方块管理对象
static GameScore_t g_game_score;                        // 分数对象
static GameState_t g_game_state = GAME_STATE_RUNNING;

// Game Over UI对象（全局，方便显示/隐藏）
static lv_obj_t *game_over_cont = NULL;   // 提示容器
static lv_obj_t *game_over_label = NULL;  // 提示文本
static lv_obj_t *game_restart_btn = NULL; // 重启按钮
lv_timer_t *refresh_all_timer;
// 7种标准方块形状（4x4，1=有方块，0=无方块）
static const uint8_t g_block_shapes[7][4][4] = {
    {{0, 0, 0, 0}, {1, 1, 1, 1}, {0, 0, 0, 0}, {0, 0, 0, 0}}, // I型
    {{1, 1, 0, 0}, {1, 1, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}}, // O型
    {{0, 1, 0, 0}, {1, 1, 1, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}}, // T型
    {{0, 0, 1, 0}, {1, 1, 1, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}}, // L型
    {{1, 0, 0, 0}, {1, 1, 1, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}}, // J型
    {{0, 1, 1, 0}, {1, 1, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}}, // S型
    {{1, 1, 0, 0}, {0, 1, 1, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}}  // Z型
};

// 方块颜色表（16位色，0=背景白，1-6=方块色）
// static const lv_color_t g_block_colors[] = {
//     lv_color_hex(0xFFFFFF), // 0：白色（背景）
//     lv_color_hex(0xFF0000), // 1：红色
//     lv_color_hex(0x00FF00), // 2：绿色
//     lv_color_hex(0x0000FF), // 3：蓝色
//     lv_color_hex(0xFFFF00), // 4：黄色
//     lv_color_hex(0xFF00FF), // 5：紫色
//     lv_color_hex(0x00FFFF)  // 6：青色
// };

/**
 * @brief 创建并初始化游戏主区域画布
 *
 * @return lv_obj_t* 返回画布对象，后续游戏逻辑中用它刷新方块
 */
lv_obj_t *game_canvas_init(void)
{
    // 创建画布（父对象为当前屏幕，后续可改为自定义主容器）
    lv_obj_t *canvas = lv_canvas_create(lv_scr_act());
    if (canvas == NULL) // 防创建失败
        return NULL;
    // 绑定缓存到画布（LVGL8.3关键API，指定缓存地址、尺寸、颜色深度）
    lv_canvas_set_buffer(canvas, game_canvas_buf, CANVAS_W, CANVAS_H, LV_IMG_CF_TRUE_COLOR);
    // 设置画布位置（示例：屏幕左上角,根据你的屏幕尺寸调整）
    lv_obj_set_pos(canvas, 5, 8);
    // 先填充画布背景（可改颜色）
    lv_canvas_fill_bg(canvas, lv_color_hex(0x000000), LV_OPA_COVER);

    lv_draw_line_dsc_t line_dsc; // 定义线条绘制样式
    lv_draw_line_dsc_init(&line_dsc);
    line_dsc.color = lv_color_hex(0xFFA500); // 线条颜色
    line_dsc.width = 1;                      // 线条宽度
    // 绘制初始网格（格子线，清晰区分游戏区域）
    for (uint8_t col = 1; col < GAME_COL; col++) // 画竖线
    {
        uint16_t x = col * BLOCK_SIZE; // 竖线x坐标
        lv_point_t points_1[] = {
            {x, 0},       // 起点
            {x, CANVAS_H} // 终点
        };
        lv_canvas_draw_line(canvas, points_1, 2, &line_dsc);
    }
    for (uint8_t row = 1; row < GAME_ROW; row++) // 画横线
    {
        int32_t y = row * BLOCK_SIZE; // 横线y坐标
        lv_point_t points_2[] = {
            {0, y},       // 起点
            {CANVAS_W, y} // 终点
        };
        lv_canvas_draw_line(canvas, points_2, 2, &line_dsc);
    }
    // lv_obj_update_layout(canvas);

    return canvas;
}

// 6. 核心工具函数：绘制单个格子（内部调用，无需外部触发）
static void draw_grid(lv_obj_t *canvas, uint8_t col, uint8_t row, uint8_t color_idx)
{
    if (col >= GAME_COL || row >= GAME_ROW)
        return; // 防止越界（超出游戏区不绘制）
    // 计算格子在画布上的像素坐标（+1、-2是为了避开网格线，保持界面清晰）
    int32_t x = col * BLOCK_SIZE + 1;
    int32_t y = row * BLOCK_SIZE + 1;
    // 画填充矩形（单个格子），颜色从颜色表中取
    // lv_canvas_fill_rect(canvas, x, y, BLOCK_SIZE - 2, BLOCK_SIZE - 2, lv_color_hex(0x00FFFF));

    lv_draw_rect_dsc_t grid_dsc;
    lv_draw_rect_dsc_init(&grid_dsc);
    grid_dsc.bg_color = lv_color_hex(0x00FFFF);
    lv_canvas_draw_rect(canvas, x, y, BLOCK_SIZE - 2, BLOCK_SIZE - 2, &grid_dsc);
}

// 7. 刷新全部界面（游戏循环中定时调用，如每100ms一次，处理方块下落）
void game_block_refresh_all(void)
{
    lv_obj_t *canvas = g_game_block.canvas;
    if (canvas == NULL)
        return;

    // 步骤1：清空画布，重新绘制背景和网格（与game_canvas_init中一致，避免残留）
    // lv_canvas_fill_bg(canvas, lv_color_hex(0xFFFFFF), LV_OPA_COVER);
    lv_canvas_fill_bg(canvas, lv_color_hex(0x000000), LV_OPA_COVER);

    lv_draw_line_dsc_t line_dsc; // 定义线条绘制样式
    lv_draw_line_dsc_init(&line_dsc);
    line_dsc.color = lv_color_hex(0xFFA500); // 线条颜色
    line_dsc.width = 1;                      // 线条宽度
    // 绘制初始网格（格子线，清晰区分游戏区域）
    for (uint8_t col = 1; col < GAME_COL; col++) // 画竖线
    {
        uint16_t x = col * BLOCK_SIZE; // 竖线x坐标
        lv_point_t points_1[] = {
            {x, 0},       // 起点
            {x, CANVAS_H} // 终点
        };
        lv_canvas_draw_line(canvas, points_1, 2, &line_dsc);
    }
    for (uint8_t row = 1; row < GAME_ROW; row++) // 画横线
    {
        int32_t y = row * BLOCK_SIZE; // 横线y坐标
        lv_point_t points_2[] = {
            {0, y},       // 起点
            {CANVAS_W, y} // 终点
        };
        lv_canvas_draw_line(canvas, points_2, 2, &line_dsc);
    }

    // 步骤2：绘制已堆积的方块（遍历堆积地图，非0则按颜色索引绘制）
    for (uint8_t row = 0; row < GAME_ROW; row++)
    {
        for (uint8_t col = 0; col < GAME_COL; col++)
        {
            if (g_game_block.stack_map[row][col] != 0)
            {
                draw_grid(canvas, col, row, g_game_block.stack_map[row][col]);
            }
        }
    }

    // 步骤3：绘制当前下落的方块（遍历4x4形状数组，1则绘制对应颜色）
    for (uint8_t y = 0; y < 4; y++)
    { // 遍历方块形状的y轴（4行）
        for (uint8_t x = 0; x < 4; x++)
        { // 遍历方块形状的x轴（4列）
            // 形状数组中为1，且当前位置在游戏区内（避免超出屏幕绘制）
            if (g_game_block.curr_block_shape[y][x] == 1 &&
                (g_game_block.curr_block_x + x) >= 0 && (g_game_block.curr_block_x + x) < GAME_COL &&
                (g_game_block.curr_block_y + y) >= 0 && (g_game_block.curr_block_y + y) < GAME_ROW)
            {
                // 绘制：游戏区列=方块x偏移+形状x，游戏区行=方块y偏移+形状y
                draw_grid(canvas, g_game_block.curr_block_x + x, g_game_block.curr_block_y + y, g_game_block.curr_block_color);
            }
        }
    }

    // 步骤4：刷新画布，让所有绘制生效（LVGL8.3精准刷新，不占用过多资源）
    // lv_refr_now(NULL);
}

// 5. 初始化游戏方块管理（必须在game_canvas_init之后调用，传入画布对象）
void game_block_init(lv_obj_t *canvas)
{
    memset(&g_game_block, 0, sizeof(GameBlock_t)); // 初始化全局对象
    g_game_block.canvas = canvas;                  // 关联游戏主画布

    // 初始化堆积地图（全部设为0，即空）
    for (uint8_t row = 0; row < GAME_ROW; row++)
    {
        for (uint8_t col = 0; col < GAME_COL; col++)
        {
            g_game_block.stack_map[row][col] = 0;
        }
    }

    // 示例：随机生成第一个下落方块（这里简化为固定选第3种T型，颜色选索引3蓝色）
    memcpy(g_game_block.curr_block_shape, g_block_shapes[2], sizeof(g_game_block.curr_block_shape));
    g_game_block.curr_block_color = 3;
    // 第一个方块初始位置：水平居中（(GAME_COL-4)/2），垂直顶部（y=-1，模拟从顶部下落）
    g_game_block.curr_block_x = (GAME_COL - 4) / 2;
    g_game_block.curr_block_y = -1;

    // 首次绘制：先画堆积方块（初始为空，实际是画背景网格），再画当前下落方块
    game_block_refresh_all();
}

#if 0
// （后续游戏逻辑中用以下API刷新方块）
// 示例：绘制单个方块（x_col=列号，y_row=行号，color=方块颜色）
// void draw_single_block(lv_obj_t *canvas, uint8_t x_col, uint8_t y_row, lv_color_t color)
// {
//     int32_t x = x_col * BLOCK_SIZE;
//     int32_t y = y_row * BLOCK_SIZE;
//     // 画填充矩形（即单个方块，比格子小1px，避免覆盖网格线）
//     lv_canvas_fill_rect(canvas, x+1, y+1, BLOCK_SIZE-2, BLOCK_SIZE-2, color);
//     lv_refr_now(lv_obj_get_screen(canvas));  // 局部刷新
// }








// 2. 方块左移函数（绑定“左移”按键，调用前先检测碰撞，无碰撞才左移）
void game_block_move_left(void)
{
  // 目标位置：当前x减1，y不变
  int8_t target_x = g_game_block.curr_block_x - 1;
  int8_t target_y = g_game_block.curr_block_y;

  // 检测碰撞：无碰撞才执行左移
  if (game_block_check_collision(target_x, target_y, g_game_block.curr_block_shape) == 0)
  {
    g_game_block.curr_block_x = target_x;
    game_block_refresh_all(); // 刷新界面，显示左移效果
  }
}

// 3. 方块右移函数（绑定“右移”按键，逻辑与左移对称）
void game_block_move_right(void)
{
  // 目标位置：当前x加1，y不变
  int8_t target_x = g_game_block.curr_block_x + 1;
  int8_t target_y = g_game_block.curr_block_y;

  if (game_block_check_collision(target_x, target_y, g_game_block.curr_block_shape) == 0)
  {
    g_game_block.curr_block_x = target_x;
    game_block_refresh_all();
  }
}

// 4. 辅助函数：方块旋转（将4x4形状数组顺时针旋转90度，返回旋转后的形状）
static void game_block_rotate_shape(uint8_t src_shape[4][4], uint8_t dest_shape[4][4])
{
  // 顺时针旋转逻辑：原(x,y) → 新(y, 3-x)（4x4数组通用旋转公式）
  for (uint8_t y = 0; y < 4; y++)
  {
    for (uint8_t x = 0; x < 4; x++)
    {
      dest_shape[y][3 - x] = src_shape[x][y];
    }
  }
}

// 5. 方块旋转函数（绑定“旋转”按键，先算旋转后形状，再检测碰撞，无碰撞才生效）
void game_block_rotate(void)
{
  uint8_t rotated_shape[4][4]; // 存储旋转后的形状
  // 1. 先计算旋转后的形状
  game_block_rotate_shape(g_game_block.curr_block_shape, rotated_shape);

  // 2. 检测旋转后是否碰撞（位置不变，只变形状）
  if (game_block_check_collision(g_game_block.curr_block_x, g_game_block.curr_block_y, rotated_shape) == 0)
  {
    // 3. 无碰撞，更新当前方块形状为旋转后的形状
    memcpy(g_game_block.curr_block_shape, rotated_shape, sizeof(rotated_shape));
    game_block_refresh_all(); // 刷新界面，显示旋转效果
  }
}




// 2. 核心消行逻辑（识别满行→消除→上方方块补位，返回消行数量，用于计算分数）
static uint8_t game_block_clear_lines(void)
{
  uint8_t full_lines[GAME_ROW] = {0}; // 标记满行：1=满行，0=非满行
  uint8_t full_line_cnt = 0;          // 满行总数量

  // 步骤1：遍历堆积地图，识别所有满行（从下往上遍历，符合视觉逻辑）
  for (uint8_t row = 0; row < GAME_ROW; row++)
  {
    uint8_t is_full = 1; // 假设当前行为满行，再逐一验证
    for (uint8_t col = 0; col < GAME_COL; col++)
    {
      if (g_game_block.stack_map[row][col] == 0)
      { // 有1个格子为空，不是满行
        is_full = 0;
        break;
      }
    }
    if (is_full == 1)
    {
      full_lines[row] = 1; // 标记当前行为满行
      full_line_cnt++;     // 满行数量+1
    }
  }

  // 步骤2：消除满行，并将上方非满行往下“落”，补满空位（无闪烁，过渡自然）
  if (full_line_cnt > 0)
  {
    uint8_t target_row = GAME_ROW - 1; // 从最下方开始，接收上方下落的行
    // 从下往上遍历，跳过满行，保留非满行
    for (uint8_t row = GAME_ROW - 1; row >= 0; row--)
    {
      if (full_lines[row] == 0)
      { // 当前行非满行，复制到target_row
        memcpy(g_game_block.stack_map[target_row], g_game_block.stack_map[row],
               sizeof(g_game_block.stack_map[0]));
        target_row--; // 接收行上移1行
      }
    }
    // 补全顶部空行（消除满行后，顶部会出现空行，设为0即可）
    while (target_row >= 0)
    {
      memset(g_game_block.stack_map[target_row], 0, sizeof(g_game_block.stack_map[0]));
      target_row--;
    }
  }

  return full_line_cnt; // 返回本次消行数量，用于计算分数
}

// 3. 消行+分数更新联动函数（必须在“方块固定后”调用，即game_block_move_down中）
void game_clear_lines_and_update_score(void)
{
  // 步骤1：执行消行，获取本次消行数量
  uint8_t clear_cnt = game_block_clear_lines();
  if (clear_cnt == 0)
    return; // 无满行，直接返回，不更新分数

  // 步骤2：按消行数量计算加分（消行越多，单行列数分越高，符合游戏规则）
  switch (clear_cnt)
  {
  case 1:
    g_game_score.score += 100; // 消1行加100分
    break;
  case 2:
    g_game_score.score += 300; // 消2行加300分（鼓励多消行）
    break;
  case 3:
    g_game_score.score += 600; // 消3行加600分
    break;
  case 4:
    g_game_score.score += 1000; // 消4行（Tetris）加1000分
    break;
  default:
    break;
  }

  // 步骤3：（可选）等级升级逻辑（分数满2000分升1级，等级越高下落越快）
  uint8_t new_level = (g_game_score.score / 2000) + 1;
  if (new_level > g_game_score.level)
  {
    g_game_score.level = new_level;
    // 后续可在这里修改定时器周期（如等级2时，下落定时器从1s改为800ms，加快速度）
  }

  // 步骤4：刷新LVGL分数标签，让分数/等级实时显示在屏幕上
  if (g_game_score.score_label != NULL)
  {
    lv_label_set_text_fmt(g_game_score.score_label, "Score: %d | Level: %d",
                          g_game_score.score, g_game_score.level);
    // （可选）刷新标签所在屏幕，确保立即显示（部分LVGL版本需手动触发）
    lv_refr_now(lv_obj_get_screen(g_game_score.score_label));
  }
}



// 复用之前的宏定义、全局对象（无需重复定义，确保一致）
// #define BLOCK_SIZE    16  #define GAME_COL      10  #define GAME_ROW      20
// static GameBlock_t g_game_block;  static GameScore_t g_game_score;
// 新增：全局游戏状态（标记运行/结束，控制定时器、按键响应）


// 1. 核心：游戏结束判断函数（返回1=游戏结束，0=正常）
// 调用时机：每次生成新方块后（方块落地固定，新方块创建完成时）
static uint8_t game_check_over(void)
{
  // 结束条件：新方块的初始位置（x居中、y=-1），就与堆积方块碰撞
  // 说明游戏区顶部被堵死，新方块无法下落，游戏结束
  return game_block_check_collision(
      g_game_block.curr_block_x,    // 新方块初始x（居中）
      g_game_block.curr_block_y,    // 新方块初始y（-1）
      g_game_block.curr_block_shape // 新方块形状
  );
}

#endif

// 3. 回调函数：游戏重置（点击Restart按钮触发，恢复初始状态）
static void game_restart_cb(lv_event_t *e)
{
    LV_UNUSED(e); // 忽略未使用参数（LVGL8.3规范）
    // 步骤1：重置方块管理对象（堆积地图清空、新方块重新生成初始状态）
    // memset(&g_game_block, 0, sizeof(GameBlock_t));
    // 重新关联画布（避免画布对象丢失）
    // g_game_block.canvas = lv_obj_get_parent(game_over_cont); // 画布与提示容器同父（屏幕）
    // 重新初始化第一个方块（与game_block_init逻辑一致）
    uint8_t rand_shape = rand() % 7;
    uint8_t rand_color = (rand() % 6) + 1;
    memcpy(g_game_block.curr_block_shape, g_block_shapes[rand_shape], sizeof(g_game_block.curr_block_shape));
    g_game_block.curr_block_color = rand_color;
    g_game_block.curr_block_x = (GAME_COL - 4) / 2;
    g_game_block.curr_block_y = -1;
    // 重置堆积地图
    for (uint8_t row = 0; row < GAME_ROW; row++)
    {
        memset(g_game_block.stack_map[row], 0, sizeof(g_game_block.stack_map[0]));
    }
    // 步骤2：重置分数对象（分数归0、等级归1，刷新标签）
    g_game_score.score = 0;
    g_game_score.level = 1;
    lv_label_set_text_fmt(g_game_score.score_label, "Score: %d | Level: %d",
                          g_game_score.score, g_game_score.level);
    // 步骤3：重置游戏状态（恢复运行），隐藏Game Over提示UI
    g_game_state = GAME_STATE_RUNNING;
    lv_obj_add_flag(game_over_cont, LV_OBJ_FLAG_HIDDEN); // 隐藏提示
                                                         // 步骤4：重启游戏界面（刷新画布，显示初始状态）
                                                         // game_block_refresh_all();
                                                         // （关键）重启下落定时器：需手动重新使能STM32的定时器（如HAL_TIM_Base_Start_IT(&htim2)）
                                                         // 注：定时器句柄（&htim2）需替换为你项目中实际的下落定时器句柄
    lv_timer_resume(refresh_all_timer);
}

// 2. 辅助：创建Game Over提示UI（仅初始化时创建1次，后续通过显示/隐藏控制）
static void game_over_ui_create(void)
{
    if (game_over_cont != NULL)
        return; // 防止重复创建

    // 步骤1：创建半透明容器（居中显示，覆盖部分游戏区，突出提示，不遮挡全部）
    game_over_cont = lv_obj_create(lv_scr_act());
    lv_obj_set_size(game_over_cont, 350, 190);                                       // 适配小屏，尺寸适中
    lv_obj_center(game_over_cont);                                                   // 容器屏幕居中
    lv_obj_set_style_bg_color(game_over_cont, lv_color_hex(0x000000), LV_PART_MAIN); // 黑底
    lv_obj_set_style_bg_opa(game_over_cont, 180, LV_PART_MAIN);                      // 半透明（0-255，180不刺眼）

    // 步骤2：创建Game Over提示文本（居中，字体稍大，清晰醒目）
    game_over_label = lv_label_create(game_over_cont);
    lv_label_set_text(game_over_label, "Game Over!");
    lv_obj_set_style_border_width(game_over_label, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_radius(game_over_label, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(game_over_label, lv_color_hex(0x00ff00), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(game_over_label, &lv_font_montserrat_20, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(game_over_label, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_letter_space(game_over_label, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(game_over_label, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(game_over_label, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(game_over_label, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_top(game_over_label, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(game_over_label, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(game_over_label, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(game_over_label, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(game_over_label, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_pos(game_over_label, 100, 20); // 文本在容器内偏上，留空间给按钮

    // 步骤3：创建重置按钮（绑定重启函数，用户点击可重新开始）
    game_restart_btn = lv_btn_create(game_over_cont);
    lv_obj_set_size(game_restart_btn, 150, 50); // 按钮尺寸适中，易点击
    lv_obj_set_pos(game_restart_btn, 100, 70);  // 按钮在文本下方，居中
    // 按钮文本（重置提示）
    lv_obj_t *btn_label = lv_label_create(game_restart_btn);
    lv_label_set_text(btn_label, "Restart Game");
    lv_obj_center(btn_label); // 文本在按钮内居中
    // 绑定按钮回调：点击后执行游戏重置
    lv_obj_add_event_cb(game_restart_btn, game_restart_cb, LV_EVENT_CLICKED, NULL);

    // 初始隐藏提示UI（游戏运行时不显示，结束后再显示）
    lv_obj_add_flag(game_over_cont, LV_OBJ_FLAG_HIDDEN);
}

// 触发游戏结束（调用后执行“暂停操作+显示提示”）
void game_trigger_over(void)
{
    // 步骤1：更新游戏状态为“结束”，暂停所有操作响应
    g_game_state = GAME_STATE_GAME_OVER;
    // 暂停下落定时器（停止方块自动下落，需替换为你的定时器句柄）
    lv_timer_pause(refresh_all_timer);
    // 步骤3：显示Game Over提示UI（让用户看到结束信息和重置按钮）
    lv_obj_clear_flag(game_over_cont, LV_OBJ_FLAG_HIDDEN);
}

#if 0

// 6. 补充：修改前序操作函数，添加“状态判断”（游戏结束后不响应操作）
// 需修改的函数：game_block_move_left/right/rotate/move_down，每个函数开头加如下代码
/* 示例（以game_block_move_left为例，其他3个函数修改方式完全一致）：
void game_block_move_left(void)
{
    // 新增：游戏结束，不执行左移
    if(g_game_state == GAME_STATE_GAME_OVER) return;

    // 原有逻辑不变...
    int8_t target_x = g_game_block.curr_block_x - 1;
    int8_t target_y = g_game_block.curr_block_y;
    if(game_block_check_collision(target_x, target_y, g_game_block.curr_block_shape) == 0) {
        g_game_block.curr_block_x = target_x;
        game_block_refresh_all();
    }
}
*/

// 7. 联动结束判断：修改game_block_move_down，在生成新方块后判断是否结束
/* 修改后的game_block_move_down关键代码片段（仅保留核心联动部分）：
void game_block_move_down(void)
{
    // 新增：游戏结束，不执行下落
    if(g_game_state == GAME_STATE_GAME_OVER) return;

    int8_t target_y = g_game_block.curr_block_y + 1;
    if(game_block_check_collision(g_game_block.curr_block_x, target_y, g_game_block.curr_block_shape) == 1) {
        // 1. 方块固定到堆积地图（原有逻辑不变）...
        // 2. 生成新方块（原有逻辑不变）...
        uint8_t rand_shape = rand() % 7;
        uint8_t rand_color = (rand() % 6) + 1;
        memcpy(g_game_block.curr_block_shape, g_block_shapes[rand_shape], sizeof(g_game_block.curr_block_shape));
        g_game_block.curr_block_color = rand_color;
        g_game_block.curr_block_x = (GAME_COL - 4) / 2;
        g_game_block.curr_block_y = -1;

        // 3. 新增：判断新方块是否导致游戏结束
        if(game_check_over() == 1) {
            game_trigger_over();  // 触发Game Over（暂停定时器+显示提示）
            return;  // 结束函数，不执行后续刷新
        }

        // 4. 消行+更新分数（原有逻辑不变）
        game_clear_lines_and_update_score();
    } else {
        g_game_block.curr_block_y = target_y;
    }
    game_block_refresh_all();
}
*/

#include "stm32f1xx_hal.h" // 需替换为你的STM32型号对应的HAL头文件（如F4为stm32f4xx_hal.h）
#include "lvgl.h"
#include <string.h>
#include <stdlib.h>

// ###########################################################################
// 1. 全局宏定义（统一配置，后续可灵活调整）
// ###########################################################################
#define BLOCK_SIZE 16                    // 单个方块像素尺寸（适配240x320等小屏）
#define GAME_COL 10                      // 游戏区列数（标准10列）
#define GAME_ROW 20                      // 游戏区行数（标准20行）
#define CANVAS_W (GAME_COL * BLOCK_SIZE) // 游戏画布宽度
#define CANVAS_H (GAME_ROW * BLOCK_SIZE) // 游戏画布高度
#define FALL_TIMER &htim2                // 方块下落定时器句柄（需替换为你项目中的定时器，如&htim3）

// ###########################################################################
// 2. 全局数据结构（游戏状态、方块、分数管理，跨函数调用）
// ###########################################################################

// 方块管理结构体
typedef struct
{
  lv_obj_t *canvas;                      // 关联游戏画布
  uint8_t stack_map[GAME_ROW][GAME_COL]; // 堆积方块地图（0=空，非0=颜色索引）
  uint8_t curr_block_shape[4][4];        // 当前下落方块形状（4x4）
  uint8_t curr_block_color;              // 当前方块颜色索引
  int8_t curr_block_x;                   // 当前方块列偏移（游戏区）
  int8_t curr_block_y;                   // 当前方块行偏移（游戏区）
} GameBlock_t;
static GameBlock_t g_game_block;

// 分数管理结构体
typedef struct
{
  lv_obj_t *score_label; // 关联LVGL分数标签
  uint32_t score;        // 当前分数
  uint8_t level;         // 当前等级（分数满2000升1级）
} GameScore_t;
static GameScore_t g_game_score;




// ###########################################################################
// 3. 硬件相关声明（需用户根据项目补充实现）
// ###########################################################################
TIM_HandleTypeDef htim2;        // 需替换为你项目中的定时器句柄（与FALL_TIMER一致）
// LVGL显示/输入设备初始化（用户已实现，此处声明）
static void lv_port_disp_init(void);
static void lv_port_indev_init(void);

// ###########################################################################
// 4. 游戏核心工具函数（碰撞检测、形状旋转、单个格子绘制）
// ###########################################################################
// 碰撞检测（1=碰撞，0=无碰撞）
static uint8_t game_block_check_collision(int8_t target_x, int8_t target_y, uint8_t target_shape[4][4])
{
  for (uint8_t y = 0; y < 4; y++)
  {
    for (uint8_t x = 0; x < 4; x++)
    {
      if (target_shape[y][x] == 1)
      {
        int8_t real_col = target_x + x;
        int8_t real_row = target_y + y;
        // 边界碰撞（上<0允许）
        if (real_col < 0 || real_col >= GAME_COL || real_row >= GAME_ROW)
          return 1;
        // 堆积方块碰撞（仅检测游戏区内）
        if (real_row >= 0 && g_game_block.stack_map[real_row][real_col] != 0)
          return 1;
      }
    }
  }
  return 0;
}

// 方块形状顺时针旋转90度
static void game_block_rotate_shape(uint8_t src_shape[4][4], uint8_t dest_shape[4][4])
{
  for (uint8_t y = 0; y < 4; y++)
  {
    for (uint8_t x = 0; x < 4; x++)
    {
      dest_shape[y][3 - x] = src_shape[x][y];
    }
  }
}


// ###########################################################################
// 5. 游戏UI模块初始化（画布、分数标签、Game Over提示）
// ###########################################################################
// 游戏主画布初始化（返回画布对象）
static lv_color_t game_canvas_buf[CANVAS_W * CANVAS_H]; // 画布缓存（静态防栈溢出）
lv_obj_t *game_canvas_init(void)
{
  lv_obj_t *canvas = lv_canvas_create(lv_scr_act());
  if (canvas == NULL)
    return NULL;
  // 绑定缓存
  lv_canvas_set_buffer(canvas, game_canvas_buf, CANV_W, CANV_H, LV_IMG_CF_TRUE_COLOR);
  // 画布位置（x=10,y=10，可按屏幕尺寸调整）
  lv_obj_set_pos(canvas, 10, 10);
  // 初始画网格（白底+浅灰线条）
  lv_canvas_fill_bg(canvas, lv_color_hex(0xFFFFFF), LV_OPA_COVER);
  lv_color_t line_color = lv_color_hex(0xE0E0E0);
  // 竖线
  for (uint8_t col = 1; col < GAME_COL; col++)
  {
    lv_canvas_draw_line(canvas, col * BLOCK_SIZE, 0, col * BLOCK_SIZE, CANV_H, line_color);
  }
  // 横线
  for (uint8_t row = 1; row < GAME_ROW; row++)
  {
    lv_canvas_draw_line(canvas, 0, row * BLOCK_SIZE, CANV_W, row * BLOCK_SIZE, line_color);
  }
  lv_refr_now(lv_obj_get_screen(canvas));
  return canvas;
}


// ###########################################################################
// 6. 游戏逻辑模块（方块操作、消行、结束判断、重置）
// ###########################################################################

// 方块左移
void game_block_move_left(void)
{
  if (g_game_state == GAME_STATE_GAME_OVER)
    return;
  int8_t target_x = g_game_block.curr_block_x - 1;
  if (game_block_check_collision(target_x, g_game_block.curr_block_y, g_game_block.curr_block_shape) == 0)
  {
    g_game_block.curr_block_x = target_x;
    game_block_refresh_all();
  }
}

// 方块右移
void game_block_move_right(void)
{
  if (g_game_state == GAME_STATE_GAME_OVER)
    return;
  int8_t target_x = g_game_block.curr_block_x + 1;
  if (game_block_check_collision(target_x, g_game_block.curr_block_y, g_game_block.curr_block_shape) == 0)
  {
    g_game_block.curr_block_x = target_x;
    game_block_refresh_all();
  }
}

// 方块旋转
void game_block_rotate(void)
{
  if (g_game_state == GAME_STATE_GAME_OVER)
    return;
  uint8_t rotated_shape[4][4];
  game_block_rotate_shape(g_game_block.curr_block_shape, rotated_shape);
  if (game_block_check_collision(g_game_block.curr_block_x, g_game_block.curr_block_y, rotated_shape) == 0)
  {
    memcpy(g_game_block.curr_block_shape, rotated_shape, sizeof(rotated_shape));
    game_block_refresh_all();
  }
}

// 消行+分数更新
static uint8_t game_block_clear_lines(void)
{
  uint8_t full_lines[GAME_ROW] = {0};
  uint8_t full_cnt = 0;
  // 识别满行
  for (uint8_t row = 0; row < GAME_ROW; row++)
  {
    uint8_t is_full = 1;
    for (uint8_t col = 0; col < GAME_COL; col++)
    {
      if (g_game_block.stack_map[row][col] == 0)
      {
        is_full = 0;
        break;
      }
    }
    if (is_full)
    {
      full_lines[row] = 1;
      full_cnt++;
    }
  }
  // 消行+补位
  if (full_cnt > 0)
  {
    uint8_t target_row = GAME_ROW - 1;
    for (uint8_t row = GAME_ROW - 1; row >= 0; row--)
    {
      if (full_lines[row] == 0)
      {
        memcpy(g_game_block.stack_map[target_row], g_game_block.stack_map[row], sizeof(g_game_block.stack_map[0]));
        target_row--;
      }
    }
    // 补顶部空行
    while (target_row >= 0)
    {
      memset(g_game_block.stack_map[target_row], 0, sizeof(g_game_block.stack_map[0]));
      target_row--;
    }
  }
  return full_cnt;
}

void game_clear_lines_and_update_score(void)
{
  uint8_t clear_cnt = game_block_clear_lines();
  if (clear_cnt == 0)
    return;
  // 按消行数量加分
  switch (clear_cnt)
  {
  case 1:
    g_game_score.score += 100;
    break;
  case 2:
    g_game_score.score += 300;
    break;
  case 3:
    g_game_score.score += 600;
    break;
  case 4:
    g_game_score.score += 1000;
    break;
  default:
    break;
  }
  // 等级升级（满2000分升1级，加快下落）
  uint8_t new_level = (g_game_score.score / 2000) + 1;
  if (new_level > g_game_score.level)
  {
    g_game_score.level = new_level;
    // （可选）修改定时器周期（如等级2→800ms，需替换定时器句柄）
    // __HAL_TIM_SET_AUTORELOAD(FALL_TIMER, 800-1);
    // __HAL_TIM_SET_COUNTER(FALL_TIMER, 0);
  }
  // 刷新分数标签
  lv_label_set_text_fmt(g_game_score.score_label, "Score: %d | Level: %d",
                        g_game_score.score, g_game_score.level);
  lv_refr_now(lv_obj_get_screen(g_game_score.score_label));
}

// 方块下落（定时器中断调用）
void game_block_move_down(void)
{
  if (g_game_state == GAME_STATE_GAME_OVER)
    return;
  int8_t target_y = g_game_block.curr_block_y + 1;
  if (game_block_check_collision(g_game_block.curr_block_x, target_y, g_game_block.curr_block_shape) == 1)
  {
    // 方块落地，固定到堆积地图
    for (uint8_t y = 0; y < 4; y++)
    {
      for (uint8_t x = 0; x < 4; x++)
      {
        if (g_game_block.curr_block_shape[y][x] == 1)
        {
          int8_t real_col = g_game_block.curr_block_x + x;
          int8_t real_row = g_game_block.curr_block_y + y;
          if (real_col >= 0 && real_col < GAME_COL && real_row >= 0 && real_row < GAME_ROW)
          {
            g_game_block.stack_map[real_row][real_col] = g_game_block.curr_block_color;
          }
        }
      }
    }
    // 生成新方块
    uint8_t rand_shape = rand() % 7;
    uint8_t rand_color = (rand() % 6) + 1;
    memcpy(g_game_block.curr_block_shape, g_block_shapes[rand_shape], sizeof(g_game_block.curr_block_shape));
    g_game_block.curr_block_color = rand_color;
    g_game_block.curr_block_x = (GAME_COL - 4) / 2;
    g_game_block.curr_block_y = -1;
    // 判断是否游戏结束
    if (game_block_check_collision(g_game_block.curr_block_x, g_game_block.curr_block_y, g_game_block.curr_block_shape) == 1)
    {
      game_trigger_over();
      return;
    }
    // 消行+更新分数
    game_clear_lines_and_update_score();
  }
  else
  {
    // 正常下落
    g_game_block.curr_block_y = target_y;
  }
  game_block_refresh_all();
}

// 游戏结束判断（新方块生成后调用）
static uint8_t game_check_over(void)
{
  return game_block_check_collision(g_game_block.curr_block_x, g_game_block.curr_block_y, g_game_block.curr_block_shape);
}



// ###########################################################################
// 8. 中断服务函数（定时器+按键，需用户匹配GPIO/定时器）
// ###########################################################################
// 方块下落定时器中断（需与FALL_TIMER句柄一致，如TIM2_IRQHandler）
void TIM2_IRQHandler(void)
{
  HAL_TIM_IRQHandler(&htim2);
}

// 定时器中断回调（HAL库自动调用，触发方块下落）
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
  if (htim->Instance == TIM2)
  { // 需替换为你的定时器实例（如TIM3）
    game_block_move_down();
  }
}


// 按键中断回调（匹配上述GPIO，执行对应操作）
void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
  HAL_Delay(10); // 消抖（简单软件消抖，适配单片机）
  switch (GPIO_Pin)
  {
  case GPIO_PIN_0:
    if (HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_0) == GPIO_PIN_RESET)
    {
      game_block_move_left();
    }
    break;
  case GPIO_PIN_1:
    if (HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_1) == GPIO_PIN_RESET)
    {
      game_block_move_right();
    }
    break;
  case GPIO_PIN_2:
    if (HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_2) == GPIO_PIN_RESET)
    {
      game_block_rotate();
    }
    break;
  case GPIO_PIN_3:
    if (HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_3) == GPIO_PIN_RESET)
    {
      game_block_move_down(); // 快速下落（手动触发一次下落）
    }
    break;
  default:
    break;
  }
}
#endif
// 1. 核心工具函数：碰撞检测（判断方块在目标位置是否碰撞，返回1=碰撞，0=无碰撞）
// （所有移动/旋转操作前，必须先调用此函数判断，避免穿墙/叠块）
static uint8_t game_block_check_collision(int8_t target_x, int8_t target_y, uint8_t target_shape[4][4])
{
    // 遍历方块4x4形状，逐个判断每个小方块的目标位置是否合法
    for (uint8_t y = 0; y < 4; y++)
    {
        for (uint8_t x = 0; x < 4; x++)
        {
            // 只判断形状中有方块的位置（1=有方块）
            if (target_shape[y][x] == 1)
            {
                int8_t real_col = target_x + x; // 目标位置的游戏区列号
                int8_t real_row = target_y + y; // 目标位置的游戏区行号

                // 碰撞条件1：超出游戏区边界（左<0、右>=列数、下>=行数；上<0允许，模拟顶部下落）
                if (real_col < 0 || real_col >= GAME_COL || real_row >= GAME_ROW)
                {
                    return 1; // 碰撞
                }

                // 碰撞条件2：碰到已堆积的方块（real_row>=0才判断，避免检测顶部未进入游戏区的位置）
                if (real_row >= 0 && g_game_block.stack_map[real_row][real_col] != 0)
                {
                    return 1; // 碰撞
                }
            }
        }
    }
    return 0; // 无碰撞，可移动/旋转
}

// 8. 示例：方块下落函数（绑定到定时器或按键，调用后方块下移1行并刷新）
// void game_block_move_down(void)
// {
//   // （简化逻辑，暂不判断碰撞，后续可补充：判断curr_block_y+1后是否撞底/撞堆积方块）
//   g_game_block.curr_block_y += 1;
//   // 下移后刷新界面，视觉上看到方块下落
//   game_block_refresh_all();
// }

// 6. 优化版方块下落函数（补充“碰撞检测”和“方块堆积”逻辑，下落到底后固定）
/*
void game_block_move_down(void)
{
  // 1. 目标位置：当前y加1
  int8_t target_y = g_game_block.curr_block_y + 1;

  // 2. 检测下落是否碰撞（撞底/撞堆积方块）
  if(game_block_check_collision(g_game_block.curr_block_x, target_y, g_game_block.curr_block_shape) == 1)
  {
    // 3. 碰撞：说明方块已落地，将当前方块“固定”到堆积地图中
    for (uint8_t y = 0; y < 4; y++)
    {
      for (uint8_t x = 0; x < 4; x++)
      {
        if (g_game_block.curr_block_shape[y][x] == 1)
        {
          int8_t real_col = g_game_block.curr_block_x + x;
          int8_t real_row = g_game_block.curr_block_y + y;
          // 只固定游戏区内的方块（避免顶部未进入游戏区的部分）
          if (real_col >= 0 && real_col < GAME_COL && real_row >= 0 && real_row < GAME_ROW)
          {
            g_game_block.stack_map[real_row][real_col] = g_game_block.curr_block_color;
          }
        }
      }
    }

    // 4. 生成新的下落方块（随机选形状和颜色，避免重复）
    uint8_t rand_shape = rand() % 7;       // 0~6，对应7种形状
    uint8_t rand_color = (rand() % 6) + 1; // 1~6，避开索引0的白色
    memcpy(g_game_block.curr_block_shape, g_block_shapes[rand_shape], sizeof(g_game_block.curr_block_shape));
    g_game_block.curr_block_color = rand_color;
    g_game_block.curr_block_x = (GAME_COL - 4) / 2; // 新方块水平居中
    g_game_block.curr_block_y = -1;                 // 新方块从顶部外开始下落
  }
  else
  {
    // 4. 无碰撞：正常下落1行
    g_game_block.curr_block_y = target_y;
  }

  // 5. 刷新界面，更新下落/堆积/新方块效果
  game_block_refresh_all();
}
*/
// 方块下落（定时器中断调用）
void game_block_move_down(void)
{
    if (g_game_state == GAME_STATE_GAME_OVER)
        return;
    int8_t target_y = g_game_block.curr_block_y + 1;
    if (game_block_check_collision(g_game_block.curr_block_x, target_y, g_game_block.curr_block_shape) == 1)
    {
        // 方块落地，固定到堆积地图
        for (uint8_t y = 0; y < 4; y++)
        {
            for (uint8_t x = 0; x < 4; x++)
            {
                if (g_game_block.curr_block_shape[y][x] == 1)
                {
                    int8_t real_col = g_game_block.curr_block_x + x;
                    int8_t real_row = g_game_block.curr_block_y + y;
                    if (real_col >= 0 && real_col < GAME_COL && real_row >= 0 && real_row < GAME_ROW)
                    {
                        g_game_block.stack_map[real_row][real_col] = g_game_block.curr_block_color;
                    }
                }
            }
        }
        // 生成新方块
        uint8_t rand_shape = rand() % 7;
        uint8_t rand_color = (rand() % 6) + 1;
        memcpy(g_game_block.curr_block_shape, g_block_shapes[rand_shape], sizeof(g_game_block.curr_block_shape));
        g_game_block.curr_block_color = rand_color;
        g_game_block.curr_block_x = (GAME_COL - 4) / 2;
        g_game_block.curr_block_y = -1;
        // 判断是否游戏结束
        if (game_block_check_collision(g_game_block.curr_block_x, g_game_block.curr_block_y, g_game_block.curr_block_shape) == 1)
        {
            game_trigger_over();
            return;
        }
        // 消行+更新分数
        // game_clear_lines_and_update_score();
    }
    else
    {
        // 正常下落
        g_game_block.curr_block_y = target_y;
    }
    game_block_refresh_all();
}

// 5. 游戏结束逻辑初始化（必须在UI初始化时调用，创建提示UI）
void game_over_init(void)
{
    // 创建Game Over提示UI（初始隐藏）
    game_over_ui_create();
    // 初始化游戏状态为“运行”
    g_game_state = GAME_STATE_RUNNING;
}

// 1. 初始化分数系统（需传入提前创建的LVGL分数标签，在UI初始化时调用）
void game_score_init(lv_obj_t *score_label)
{
    memset(&g_game_score, 0, sizeof(GameScore_t));
    g_game_score.score_label = score_label;
    g_game_score.score = 0; // 初始分数0
    g_game_score.level = 1; // 初始等级1

    // 首次刷新分数标签，显示初始状态（格式：Score: 0 | Level: 1）
    lv_label_set_text_fmt(g_game_score.score_label, "Score: %d | Level: %d",
                          g_game_score.score, g_game_score.level);
}

/**
 * @brief LVGL分数标签创建函数（用于快速创建分数显示组件，在UI初始化时调用）
 *
 * @return lv_obj_t* 返回标签对象，用于传入game_score_init
 */
lv_obj_t *game_score_label_create(void)
{
#if 0
  // 步骤1：创建标签父容器（避免标签位置混乱，可放在辅助信息区）
  lv_obj_t *score_cont = lv_obj_create(lv_scr_act());
  lv_obj_set_size(score_cont, 250, 100);          // 容器尺寸（适配分数文本长度）
  lv_obj_set_pos(score_cont, CANVAS_W + 20, 20); // 位置：游戏区右侧（与画布错开）

  // 步骤2：创建分数标签（父对象为容器，字体选小尺寸，节省资源）
  lv_obj_t *score_label = lv_label_create(score_cont);
  lv_obj_center(score_label);                     // 标签在容器内居中
  lv_obj_set_style_text_font(score_label, &lv_font_montserrat_20,LV_PART_MAIN|LV_STATE_DEFAULT);
#else
    lv_obj_t *score_label = lv_label_create(lv_scr_act());
    lv_obj_set_size(score_label, 250, 100);
    lv_obj_set_pos(score_label, CANVAS_W + 20, 20);
    // Write style for scrHome_labelSetup, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_border_width(score_label, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_radius(score_label, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(score_label, lv_color_hex(0x00ff00), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(score_label, &lv_font_montserrat_20, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_opa(score_label, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_letter_space(score_label, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_line_space(score_label, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(score_label, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(score_label, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_top(score_label, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_right(score_label, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(score_label, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_left(score_label, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(score_label, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
#endif
    return score_label;
}

void game_block_refresh_all_timer(lv_timer_t *timer)
{
    game_block_move_down();
}

int Playing_Triple_Tetris_init(void)
{
    // Write codes scrHome
    lv_obj_t *canvasHome = lv_obj_create(NULL);
    lv_obj_set_size(canvasHome, lv_disp_get_hor_res(NULL), lv_disp_get_ver_res(NULL));
    lv_obj_set_scrollbar_mode(canvasHome, LV_SCROLLBAR_MODE_OFF);

    // Write style for scrHome, Part: LV_PART_MAIN, State: LV_STATE_DEFAULT.
    lv_obj_set_style_bg_opa(canvasHome, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(canvasHome, lv_color_hex(0x3e5e86), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_grad_dir(canvasHome, LV_GRAD_DIR_NONE, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_scr_load(canvasHome);

    // 游戏模块初始化（严格按此顺序，不可颠倒）
    lv_obj_t *game_canvas = game_canvas_init();        // 1. 初始化画布
    lv_obj_t *score_label = game_score_label_create(); // 2. 创建分数标签
    game_score_init(score_label);                      // 3. 初始化分数
    game_over_init();                                  // 4. 初始化Game Over UI
    // srand(HAL_GetTick());                              // 5. 随机数种子（方块形状随机）
    game_block_init(game_canvas); // 6. 初始化方块（最后调用，依赖画布）

    refresh_all_timer = lv_timer_create(game_block_refresh_all_timer, 10, NULL);
}

#endif
