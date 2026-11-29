#include "string_buffer.h"
#include <stdbool.h>
#include <stddef.h>
#include <string.h>

void init_string_buffer(StringBuffer* str_buf) {
    str_buf->length = 0;
}

bool append_character_to_string_buffer(StringBuffer* str_buf, StringRange* range, const char c) {
    if (str_buf->length >= MAX_STRING_BUFFER_LENGTH) return false; // buffer is full

    str_buf->buffer[str_buf->length] = c;
    range->start = str_buf->length;
    str_buf->length++;
    range->end = str_buf->length;

    return true;
}

bool append_string_to_string_buffer(StringBuffer* str_buf, StringRange* range, const char* str) {
    size_t str_length = strlen(str);

    if (str_buf->length + str_length > MAX_STRING_BUFFER_LENGTH) return false; // buffer is full

    memcpy(str_buf->buffer + str_buf->length, str, str_length);
    range->start = str_buf->length;
    str_buf->length += str_length;
    range->end = str_buf->length;

    return true;
}

// prepend by default, so dst = src + dst
bool merge_numbers_string_buffer(StringBuffer* str_buf, const StringRange* left, const StringRange* right, StringRange* dst) {
    // Validate ranges
    if (left->start > left->end ||
            right->start > right->end ||
            left->end > str_buf->length ||
            right->end > str_buf->length) {
        return false;
    }

    if (left->start < right->end && right->start < left->end) return false; // ranges overlap, cannot merge

    size_t left_length = left->end - left->start;
    size_t right_length = right->end - right->start;

    // adjacent strings (left|right)
    if (left->end == right->start) { 
        dst->start = left->start;
        dst->end = right->end;
        return true;
    }

    // adjacent strings (right|left)
    if (right->end == left->start) {
        char temp[MAX_STRING_BUFFER_LENGTH];
        memcpy(temp, str_buf->buffer + right->start, right_length);
        memmove(str_buf->buffer + right->start, str_buf->buffer + left->start, left_length);
        memcpy(str_buf->buffer + right->start + left_length, temp, right_length);

        dst->start = right->start;
        dst->end = right->start + left_length + right_length;
        return true;
    }

    // if the two strings are not adjacent, make a new combined string in the buffer and update dst range
    if (left->end == str_buf->length) { // src is at the end of the buffer so we can just append dst
        if (right_length > MAX_STRING_BUFFER_LENGTH - str_buf->length) return false; // Not enough space in the buffer

        dst->start = str_buf->length;
        memmove(str_buf->buffer + str_buf->length, str_buf->buffer + right->start, right_length);
        dst->end = str_buf->length + right_length;

        str_buf->length += right_length;

        return true;
    }

    // both strings are in the middle of the buffer, so we need to create a new combined string in the buffer
    if (left_length + right_length > MAX_STRING_BUFFER_LENGTH - str_buf->length) return false; // Not enough space in the buffer

    size_t length = right_length + left_length;
    memmove(str_buf->buffer + str_buf->length, str_buf->buffer + left->start, left_length);
    memmove(str_buf->buffer + str_buf->length + left_length, str_buf->buffer + right->start, right_length);
    str_buf->length += length;
    dst->start = str_buf->length - length;
    dst->end = str_buf->length;

    return true;
}

// char_index is the index of the character within the string range (so 0 is the start of the string)
bool delete_character_string_buffer(StringBuffer* str_buf, StringRange* string, size_t char_index) {
    if (char_index >= string->end - string->start) return false; // char_index is out of bounds

    if (char_index == 0) {
        string->start++;
        return true;
    }

    if (char_index == string->end - string->start - 1) {
        string->end--;
        return true;
    }

    size_t length = string->end - string->start;
    memmove(str_buf->buffer + string->start + char_index, str_buf->buffer + string->start + char_index + 1, length - char_index - 1);
    string->end--;

    return true;
}

// insert_index is the index of the string to insert into
bool insert_string_buffer(StringBuffer* str_buf, const StringRange* string, const size_t insert_index, const StringRange* inserted_string, StringRange* dst) {
    if (string->start > string->end ||
        inserted_string->start > inserted_string->end ||
        string->end > str_buf->length ||
        inserted_string->end > str_buf->length) return false;

    if (insert_index > string->end - string->start) return false;
    
    char temp[MAX_STRING_BUFFER_LENGTH];
    size_t inserted_string_length = inserted_string->end - inserted_string->start;
    memcpy(temp, str_buf->buffer + inserted_string->start, inserted_string->end - inserted_string->start);

    // if string and inserted_string are adjacent (string|inserted_string)
    if (string->end == inserted_string->start) {
        memmove(str_buf->buffer + string->start + insert_index + inserted_string_length,
                str_buf->buffer + string->start + insert_index,
                string->end - string->start - insert_index);
        memcpy(str_buf->buffer + string->start + insert_index, temp, inserted_string_length);

        dst->start = string->start;
        dst->end = string->end + inserted_string_length;

        return true;
    }

    // if string and inserted_string are adjacent (inserted_string|string)
    if (inserted_string->end == string->start) {
        memmove(str_buf->buffer + inserted_string->start,
                str_buf->buffer + string->start,
                insert_index); // left
        memmove(str_buf->buffer + inserted_string->start + insert_index + inserted_string_length,
                str_buf->buffer + string->start + insert_index,
                string->end - string->start - insert_index); // right
        memcpy(str_buf->buffer + inserted_string->start + insert_index, temp, inserted_string_length);

        dst->start = inserted_string->start;
        dst->end = inserted_string->end + inserted_string_length;

        return true;
    }

    // string and inserted_string are not adjacent

    // if the string is at the end of the buffer, then we can just shift the string to the right
    if (string->end == str_buf->length) {
        memmove(str_buf->buffer + string->start + insert_index + inserted_string_length,
                str_buf->buffer + string->start + insert_index,
                string->end - string->start - insert_index);
        memcpy(str_buf->buffer + string->start + insert_index, temp, inserted_string_length);

        dst->start = string->start;
        dst->end = string->end + inserted_string_length;

        str_buf->length += inserted_string_length;

        return true;
    }

    // if inserted_string is at the end of the buffer, then we can take the place of inserted string
    if (inserted_string->end == str_buf->length) {
        memmove(str_buf->buffer + inserted_string->start,
                str_buf->buffer + string->start,
                insert_index); // left
        memcpy(str_buf->buffer + inserted_string->start + insert_index, temp, inserted_string_length); // middle
        memmove(str_buf->buffer + inserted_string->start + insert_index + inserted_string_length,
                str_buf->buffer + string->start + insert_index,
                string->end - string->start - insert_index); // right

        size_t string_length = string->end - string->start;
        dst->start = inserted_string->start;
        dst->end = inserted_string->end + string_length;

        str_buf->length += string_length;

        return true;
    }

    // if both strings are in the middle of the buffer, then we need to create a new combined string in the buffer
    size_t string_length = string->end - string->start;
    if (string_length + inserted_string_length > MAX_STRING_BUFFER_LENGTH - str_buf->length) return false; // Not enough space in the buffer

    memmove(str_buf->buffer + str_buf->length, str_buf->buffer + string->start, insert_index); // left
    memcpy(str_buf->buffer + str_buf->length + insert_index, temp, inserted_string_length); // middle
    memmove(str_buf->buffer + str_buf->length + insert_index + inserted_string_length,
            str_buf->buffer + string->start + insert_index,
            string->end - string->start - insert_index); // right

    dst->start = str_buf->length;
    dst->end = str_buf->length + string_length + inserted_string_length;

    str_buf->length += string_length + inserted_string_length;

    return true;
}

void get_string_string_buffer(const StringBuffer* str_buf, const StringRange* range, char* out) {
    if (range->start > range->end || range->end > str_buf->length) {
        out[0] = '\0'; // Invalid range, return empty string
        return;
    }

    size_t length = range->end - range->start;
    memcpy(out, str_buf->buffer + range->start, length);
    out[length] = '\0'; // Null-terminate the output string
}