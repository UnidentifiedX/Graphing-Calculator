#include "graph_page.h"
#include "st7789/st7789.h"
#include "calculator/keystrokes.h"
#include "calculator/pages/graphing_page.h"
#include "calculator/pages/calculator_page.h"
#include "calculator/ui/graph_drawer.h"
#include <stdio.h>
#include "pico/stdlib.h"

static const uint16_t GRAPH_PAGE_EXPRESSION_BG_COLOR = COLOR565(255, 255, 255); // white

static void keystroke_to_action(PageManager* manager, Keystroke key);
static void plot(ST7789* display);
static void trace(ST7789* display, uint16_t old_cursor_x, uint16_t new_cursor_x);

typedef enum {
    GRAPH_PAGE_MODE_PLOT,
    GRAPH_PAGE_MODE_TRACE
} GraphPageMode;

typedef struct {
    double x_min;
    double x_max;
    double y_min;
    double y_max;
    uint16_t cursor_x[GRAPHING_PAGE_MAX_PLOTS]; // in pixel space
    size_t current_selected_plot_index;
    GraphPageMode mode;
} GraphPageData;

static GraphPageData graph_page_data = {
    .x_min = -10.0,
    .x_max = 10.0,
    .y_min = -10.0,
    .y_max = 10.0,
    .cursor_x = {ST7789_WIDTH / 2},
    .current_selected_plot_index = 0,
    .mode = GRAPH_PAGE_MODE_PLOT
};

static void init(Page* self, PageManager* manager) {
    ST7789* display = &manager->display;
    clear_display(display, GRAPH_PAGE_EXPRESSION_BG_COLOR, true);
    graph_page_data.mode = GRAPH_PAGE_MODE_PLOT;
    for (size_t i = 0; i < GRAPHING_PAGE_MAX_PLOTS; i++) {
        graph_page_data.cursor_x[i] = ST7789_WIDTH / 2;
    }
    graph_page_data.current_selected_plot_index = 0;
    plot(display);
}

static void on_key(Page* self, PageManager* manager, Keystroke key) {
    keystroke_to_action(manager, key);
}

static void on_tick(Page* self, PageManager* manager) {
    
}

Page graph_page = {
    .init = init,
    .on_key = on_key,
    .on_tick = on_tick,
    .data = &graph_page_data
};

static void keystroke_to_action(PageManager* manager, Keystroke key) {
    uint16_t old_cursor_x = graph_page_data.cursor_x[graph_page_data.current_selected_plot_index];

    switch (key) {
        case KEYSTROKE_QUIT: set_page(manager, &calculator_page); return;
        case KEYSTROKE_GRAPH: set_page(manager, &graphing_page); return;
        case KEYSTROKE_TRACE: {
            graph_page_data.mode = GRAPH_PAGE_MODE_TRACE;
            trace(&manager->display, old_cursor_x, old_cursor_x);
            break;
        }
        case KEYSTROKE_RIGHT: {
            if (old_cursor_x < ST7789_WIDTH - 1 && graph_page_data.mode == GRAPH_PAGE_MODE_TRACE) {
                graph_page_data.cursor_x[graph_page_data.current_selected_plot_index]++;
                trace(&manager->display, old_cursor_x, graph_page_data.cursor_x[graph_page_data.current_selected_plot_index]);
            }
            break;
        }
        case KEYSTROKE_LEFT: {
            if (old_cursor_x > 0 && graph_page_data.mode == GRAPH_PAGE_MODE_TRACE) {
                graph_page_data.cursor_x[graph_page_data.current_selected_plot_index]--;
                trace(&manager->display, old_cursor_x, graph_page_data.cursor_x[graph_page_data.current_selected_plot_index]);
            }
            break;
        }
        case KEYSTROKE_DOWN: {
            if (graph_page_data.current_selected_plot_index < GRAPHING_PAGE_MAX_PLOTS - 1 && 
                    graph_page_data.mode == GRAPH_PAGE_MODE_TRACE &&
                    ((GraphingPageData*)graphing_page.data)->plotting_expressions[graph_page_data.current_selected_plot_index + 1].expression.size != 0) {
                clear_cursor(&manager->display, 
                    ((GraphingPageData*)graphing_page.data)->plotting_expressions, GRAPHING_PAGE_MAX_PLOTS, 
                    graph_page_data.current_selected_plot_index,
                    line_colors,
                    0, 0, ST7789_WIDTH, ST7789_HEIGHT,
                    graph_page_data.x_min, graph_page_data.x_max,
                    graph_page_data.y_min, graph_page_data.y_max,
                    old_cursor_x);
                graph_page_data.current_selected_plot_index++;
                trace(&manager->display, old_cursor_x, graph_page_data.cursor_x[graph_page_data.current_selected_plot_index]);
            }
            break;
        }
        case KEYSTROKE_UP: {
            if (graph_page_data.current_selected_plot_index > 0 && 
                    graph_page_data.mode == GRAPH_PAGE_MODE_TRACE &&
                    ((GraphingPageData*)graphing_page.data)->plotting_expressions[graph_page_data.current_selected_plot_index - 1].expression.size != 0) {
                clear_cursor(&manager->display, 
                    ((GraphingPageData*)graphing_page.data)->plotting_expressions, GRAPHING_PAGE_MAX_PLOTS, 
                    graph_page_data.current_selected_plot_index,
                    line_colors,
                    0, 0, ST7789_WIDTH, ST7789_HEIGHT,
                    graph_page_data.x_min, graph_page_data.x_max,
                    graph_page_data.y_min, graph_page_data.y_max,
                    old_cursor_x);
                graph_page_data.current_selected_plot_index--;
                trace(&manager->display, old_cursor_x, graph_page_data.cursor_x[graph_page_data.current_selected_plot_index]);
            }
            break;
        }
    }
}

static void plot(ST7789* display) {
    clear_display(display, GRAPH_PAGE_EXPRESSION_BG_COLOR, true);
    draw_axes(display, 0, 0, ST7789_WIDTH, ST7789_HEIGHT, graph_page_data.x_min, graph_page_data.x_max, graph_page_data.y_min, graph_page_data.y_max);

    PlottingExpression* expressions = ((GraphingPageData*)graphing_page.data)->plotting_expressions;

    plot_expressions(display, 
        expressions,
        GRAPHING_PAGE_MAX_PLOTS,
        0, 0, ST7789_WIDTH, ST7789_HEIGHT,
        graph_page_data.x_min, graph_page_data.x_max,
        graph_page_data.y_min, graph_page_data.y_max,
        0, ST7789_WIDTH,
        line_colors
    );
}

// calculates both cursor position and the x and y values of the function
static void trace(ST7789* display, uint16_t old_cursor_x, uint16_t new_cursor_x) {
    if (graph_page_data.mode != GRAPH_PAGE_MODE_TRACE) return;

    double dx = (graph_page_data.x_max - graph_page_data.x_min) / ST7789_WIDTH;
    double dy = (graph_page_data.y_max - graph_page_data.y_min) / ST7789_HEIGHT;

    Variable variable = {.name = "x", .value = 0};
    VariableEnvironment env = { .variables = &variable, .count = 1 };
    
    double x_value = graph_page_data.x_min + graph_page_data.cursor_x[graph_page_data.current_selected_plot_index] * dx;
    variable.value = x_value;

    PlottingExpression* expressions = ((GraphingPageData*)graphing_page.data)->plotting_expressions;

    if (expressions[graph_page_data.current_selected_plot_index].expression.size != 0) {
        double y_value = evaluate_token_expression(&expressions[graph_page_data.current_selected_plot_index].expression, &env);

        char x_str[20];
        char y_str[20];
        snprintf(x_str, sizeof(x_str), "x=%.6f", x_value);
        snprintf(y_str, sizeof(y_str), "y=%.6f", y_value);

        // clear out the area where the x and y values will be displayed
        st7789_fill_rect(display, 0, 215, MAX(sizeof(x_str), sizeof(y_str)) * FONT_WIDTH_6x8, 30, GRAPH_PAGE_EXPRESSION_BG_COLOR); 
        // sizeof doesnt even make sense here because its obviously 20 but it works for now. so change later.

        draw_cursor(display, expressions, GRAPHING_PAGE_MAX_PLOTS, graph_page_data.current_selected_plot_index,
            line_colors,
            0, 0, ST7789_WIDTH, ST7789_HEIGHT,
            graph_page_data.x_min, graph_page_data.x_max,
            graph_page_data.y_min, graph_page_data.y_max,
            old_cursor_x, new_cursor_x);

        st7789_draw_string(display, 5, 220, x_str, COLOR565(0, 0, 0), 1, GRAPH_PAGE_EXPRESSION_BG_COLOR);
        st7789_draw_string(display, 5, 230, y_str, COLOR565(0, 0, 0), 1, GRAPH_PAGE_EXPRESSION_BG_COLOR);
    }
}