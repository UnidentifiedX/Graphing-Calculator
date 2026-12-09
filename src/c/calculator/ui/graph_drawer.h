#pragma once

#include "st7789/st7789.h"
#include "calculator/evaluator/token_expression.h"
#include "calculator/pages/graphing_page.h"

void draw_axes(ST7789* display, uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2,
                double x_min, double x_max, double y_min, double y_max);
// void plot_expression(ST7789* display, TokenExpression* expr,
//                         uint16_t x1, uint16_t y1,
//                         uint16_t x2, uint16_t y2,
//                         double x_min, double x_max,
//                         double y_min, double y_max,
//                         uint16_t x1_clip, uint16_t x2_clip,
//                         uint16_t color);
void plot_expressions(ST7789* display, PlottingExpression* expressions, size_t count,
                        uint16_t x1, uint16_t y1,
                        uint16_t x2, uint16_t y2,
                        double x_min, double x_max,
                        double y_min, double y_max,
                        uint16_t x1_clip, uint16_t x2_clip,
                        const uint16_t* colors);
void clear_cursor(ST7789* display, 
                    PlottingExpression* expressions, size_t count, 
                    size_t current_expression_index,
                    const uint16_t* colors,
                    uint16_t x1, uint16_t y1,
                    uint16_t x2, uint16_t y2,
                    double x_min, double x_max,
                    double y_min, double y_max,
                    double old_cursor_x);
void draw_cursor(ST7789* display, 
                    PlottingExpression* expressions, size_t count, 
                    size_t current_expression_index,
                    const uint16_t* colors,
                    uint16_t x1, uint16_t y1,
                    uint16_t x2, uint16_t y2,
                    double x_min, double x_max,
                    double y_min, double y_max,
                    double old_cursor_x, double new_cursor_x);