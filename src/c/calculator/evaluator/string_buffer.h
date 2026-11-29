#pragma once

#include <assert.h>
#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

#define MAX_STRING_BUFFER_LENGTH 1024

static_assert(MAX_STRING_BUFFER_LENGTH <= UINT16_MAX, "String buffer exceeds index capacity.");

typedef struct {
    char buffer[MAX_STRING_BUFFER_LENGTH];
    size_t length;
} StringBuffer;

typedef struct {
    uint16_t start;
    uint16_t end; // exclusive
} StringRange;

void init_string_buffer(StringBuffer* str_buf);
bool append_character_to_string_buffer(StringBuffer* str_buf, StringRange* range, const char c);
bool append_string_to_string_buffer(StringBuffer* str_buf, StringRange* range, const char* str);
bool merge_numbers_string_buffer(StringBuffer* str_buf, const StringRange* left, const StringRange* right, StringRange* dst);
bool delete_character_string_buffer(StringBuffer* str_buf, StringRange* string, size_t index);
bool insert_string_buffer(StringBuffer* str_buf, const StringRange* string, const size_t insert_index, const StringRange* inserted_string, StringRange* dst);
void get_string_string_buffer(const StringBuffer* str_buf, const StringRange* range, char* out);