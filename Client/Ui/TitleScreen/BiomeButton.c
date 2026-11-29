// Copyright (C) 2024 Paul Johnson
// Copyright (C) 2024-2025 Maxim Nesterov

// This program is free software: you can redistribute it and/or modify
// it under the terms of the GNU Affero General Public License as
// published by the Free Software Foundation, either version 3 of the
// License, or (at your option) any later version.

// This program is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU Affero General Public License for more details.

// You should have received a copy of the GNU Affero General Public License
// along with this program.  If not, see <https://www.gnu.org/licenses/>.

#include <Client/Ui/Ui.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <Client/Game.h>
#include <Client/InputData.h>
#include <Client/Renderer/Renderer.h>
#include <Client/Ui/Engine.h>

#include <Shared/pb.h>

struct biome_button_metadata
{
    char *text;
    uint8_t pos;
};

static void biome_button_on_event(struct rr_ui_element *this,
                                  struct rr_game *game)
{
    struct biome_button_metadata *data = this->data;
    if (game->input_data->mouse_buttons_up_this_tick & 1)
        rr_game_select_biome(game, data->pos);
    if (game->selected_biome != data->pos)
        game->cursor = rr_game_cursor_pointer;
}

static void draw_pixel_mc_btn(struct rr_renderer *r, float w, float h, uint32_t base_col, int is_mc, int hov, int sel)
{
    float p = 3.0f; // размер одного "пикселя"
    float ox = sel ? p : 0.0f;
    float oy = sel ? p : 0.0f;
    float x = -w / 2.0f + ox;
    float y = -h / 2.0f + oy;

    // 3D нижняя тень блока
    if (!sel) {
        rr_renderer_set_fill(r, 0xff101010);
        rr_renderer_begin_path(r);
        rr_renderer_rect(r, x + p, y + h, w, p * 1.5f);
        rr_renderer_rect(r, x + w, y + p, p * 1.5f, h);
        rr_renderer_fill(r);
    }

    // Основной фон кнопки
    uint32_t fill = is_mc ? (hov ? 0xff9c6b43 : 0xff7d5230) : (hov ? 0xff7c88b8 : 0xff6e6e6e);
    if (!is_mc && base_col != 0) fill = base_col;
    rr_renderer_set_fill(r, fill);
    rr_renderer_begin_path(r);
    rr_renderer_rect(r, x, y, w, h);
    rr_renderer_fill(r);

    // Пиксельный шум текстуры (как в камне/земле Minecraft)
    int cols = (int)(w / p);
    int rows = (int)(h / p);
    for (int gy = 1; gy < rows - 1; gy++) {
        for (int gx = 1; gx < cols - 1; gx++) {
            uint32_t hsh = (uint32_t)(gx * 374761393u + gy * 668265263u + (is_mc ? 17u : 91u));
            hsh = (hsh ^ (hsh >> 13)) * 1274126177u;
            if ((hsh & 3u) == 0u) {
                rr_renderer_set_fill(r, (hsh & 4u) ? 0x22ffffff : 0x26000000);
                rr_renderer_begin_path(r);
                rr_renderer_rect(r, x + gx * p, y + gy * p, p, p);
                rr_renderer_fill(r);
            }
        }
    }

    // Если это кнопка Minecraft — пиксельная трава сверху
    if (is_mc) {
        int grass_rows = (int)((h * 0.34f) / p);
        rr_renderer_set_fill(r, hov ? 0xff6ee048 : 0xff52b035);
        rr_renderer_begin_path(r);
        rr_renderer_rect(r, x, y, w, grass_rows * p);
        for (int gx = 0; gx < cols; gx++) {
            uint32_t gh = (uint32_t)(gx * 2654435761u);
            int drop = (gh >> 29) & 1;
            if (drop) rr_renderer_rect(r, x + gx * p, y + grass_rows * p, p, p);
        }
        rr_renderer_fill(r);
    }

    // Пиксельные 3D-фаски Minecraft GUI (светлая верх/лево, тёмная низ/право)
    rr_renderer_set_fill(r, hov ? 0x99d0dcff : 0x66ffffff);
    rr_renderer_begin_path(r);
    rr_renderer_rect(r, x, y, w, p);
    rr_renderer_rect(r, x, y, p, h);
    rr_renderer_fill(r);

    rr_renderer_set_fill(r, 0x77000000);
    rr_renderer_begin_path(r);
    rr_renderer_rect(r, x, y + h - p, w, p);
    rr_renderer_rect(r, x + w - p, y, p, h);
    rr_renderer_fill(r);

    // Чёрная пиксельная внешняя рамка (без скруглений)
    rr_renderer_set_stroke(r, (hov || sel) ? 0xffffffff : 0xff0d0d0d);
    rr_renderer_set_line_width(r, p);
    rr_renderer_begin_path(r);
    rr_renderer_rect(r, x - p * 0.5f, y - p * 0.5f, w + p, h + p);
    rr_renderer_stroke(r);
}

static void biome_button_on_render(struct rr_ui_element *this, struct rr_game *game)
{
    struct biome_button_metadata *d = this->data;
    struct rr_renderer *r = game->renderer;
    int hov = (game->focused == this);
    int sel = (game->selected_biome == d->pos);
    int is_mc = (d->pos == rr_biome_id_minecraft);

    this->abs_width = 22 + rr_renderer_get_text_size(d->text) * this->abs_height / 2;
    if (this->abs_width < this->abs_height) this->abs_width = this->abs_height;

    rr_renderer_scale(r, r->scale);
    draw_pixel_mc_btn(r, this->abs_width, this->abs_height, this->fill, is_mc, hov, sel);

    float ox = sel ? 3.0f : 0.0f;
    float oy = sel ? 3.0f : 0.0f;
    float tsize = this->abs_height * 0.46f;
    rr_renderer_set_text_baseline(r, 1);
    rr_renderer_set_text_align(r, 1);
    r->state.filter.amount = 0;
    rr_renderer_set_text_size(r, tsize);

    // Жёсткая пиксельная тень текста (+3px вниз-вправо, как в шрифте Minecraft)
    rr_renderer_set_fill(r, 0xff222222);
    rr_renderer_begin_path(r);
    rr_renderer_fill_text(r, d->text, ox + 3.0f, oy + 3.0f);

    rr_renderer_set_fill(r, hov ? 0xffffffa0 : (is_mc ? 0xffffff55 : 0xffe0e0e0));
    rr_renderer_begin_path(r);
    rr_renderer_fill_text(r, d->text, ox, oy);
}

struct rr_ui_element *rr_ui_biome_button_init(char *text, uint32_t fill,
                                              uint8_t pos)
{
    float height = 36;
    struct rr_ui_element *this = rr_ui_element_init();
    struct biome_button_metadata *data = malloc(sizeof *data);
    data->pos = pos;
    data->text = text;
    this->data = data;
    this->abs_height = this->height = height;
    this->abs_width = this->width =
        10 + rr_renderer_get_text_size(text) * height / 2;
    this->on_render = biome_button_on_render;
    this->on_event = biome_button_on_event;
    rr_ui_set_background(this, fill);
    return this;
}