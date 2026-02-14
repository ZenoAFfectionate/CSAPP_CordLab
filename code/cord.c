/*
 * @file cord.c
 * @brief Implementation of cords library
 *
 * 15-513 Introduction to Computer Systems
 *
 * TODO: fill in your name and Andrew ID below
 * @author XXX <XXX@andrew.cmu.edu>
 */

#include <assert.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>

#include "cord-interface.h"
#include "xalloc.h"

/***********************************/
/* Implementation (edit this part) */
/***********************************/

/**
 * @brief Checks if a cord is valid
 * @param[in] R
 * @return
 */
bool is_cord(const cord_t *R) {
    // NULL is a valid cord
    if (R == NULL)
        return true;

    // case one: current node is a leaf node
    if (R->left == NULL && R->right == NULL) {
        if (R->data == NULL)
            return false;
        size_t len = strlen(R->data);
        return (len != 0) && (R->len == len);
    }
    // case two: current node is not a leaf node
    if (R->left == NULL || R->right == NULL)
        return false;

    // circuity check
    if (R->left->left == R || 
        R->left->right == R || 
        R->right->left == R ||
        R->right->right == R)
        return false;

    // Warning: circular when A->l = B and B->r = A
    return is_cord(R->left) && is_cord(R->right) &&
           (R->len == R->left->len + R->right->len);
}

/**
 * @brief Returns the length of a cord
 * @param[in] R
 * @return
 */
size_t cord_length(const cord_t *R) {
    return R == NULL ? 0 : R->len;
}

/**
 * @brief Allocates a new cord from a string
 * @param[in] s
 * @return
 */
const cord_t *cord_new(const char *s) {
    if (s == NULL || *s == '\0')
        return NULL;

    size_t len = strlen(s);

    // initialize cord data structure and parameters
    cord_t *node = (cord_t *)xmalloc(sizeof(cord_t));
    node->len = len;
    node->left = node->right = NULL;

    // allocate space for storing char string
    node->data = (char *)xmalloc(len + 1);
    strncpy((char *)node->data, s, len);
    ((char *)node->data)[len] = '\0';

    return node;
}

/**
 * @brief Concatenates two cords into a new cord
 * @param[in] R
 * @param[in] S
 * @return
 */
const cord_t *cord_join(const cord_t *R, const cord_t *S) {
    // judge the legacy of R and S
    // assert(is_cord(R) && is_cord(S));

    // return the other if one is NULL
    if (R == NULL)
        return S;
    if (S == NULL)
        return R;

    // create new cord node to join R and S
    cord_t *new_cord = (cord_t *)xmalloc(sizeof(cord_t));
    new_cord->len = R->len + S->len;
    new_cord->left = R;
    new_cord->right = S;
    new_cord->data = NULL;

    return new_cord;
}

/**
 * @brief Converts a cord to a string
 * @param[in] R
 * @return
 */
char *cord_tostring(const cord_t *R) {
    // base case: R is NULL then return '\0'
    if (R == NULL) {
        char *empty = (char *)xmalloc(1);
        empty[0] = '\0';
        return empty;
    }

    // if current node is leaf
    if (R->left == NULL && R->right == NULL) {
        char *result = (char *)xmalloc(R->len + 1);
        memcpy(result, R->data, R->len);
        result[R->len] = '\0';
        return result;
    }

    // if current node is not leaf
    char *l_str = cord_tostring(R->left);
    char *r_str = cord_tostring(R->right);

    char *result = (char *)xmalloc(R->len + 1);
    result[0] = '\0'; // initialize as empty string

    // copy and free
    strcat(result, l_str);
    strcat(result, r_str);
    free(l_str);
    free(r_str);

    return result;
}

/**
 * @brief Returns the character at a position in a cord
 *
 * @param[in] R  A cord
 * @param[in] i  A position in the cord
 * @return The character at position i
 *
 * @requires i is a valid position in the cord R
 */
char cord_charat(const cord_t *R, size_t i) {
    assert(R && i <= cord_length(R));

    if (R == NULL)
        return '\0';

    // base case:
    if (R->left == NULL && R->right == NULL)
        return R->data[i];

    size_t len = cord_length(R->left);
    // in l-subtree
    if (i < len) {
        return cord_charat(R->left, i);
    }
    // in r_subtree
    else {
        return cord_charat(R->right, i - len);
    }
}

/**
 * @brief Gets a substring of an existing cord
 *
 * @param[in] R   A cord
 * @param[in] lo  The low index of the substring, inclusive
 * @param[in] hi  The high index of the substring, exclusive
 * @return A cord representing the substring R[lo..hi-1]
 *
 * @requires lo and hi are valid indexes in R, with lo <= hi
 */
const cord_t *cord_sub(const cord_t *R, size_t lo, size_t hi) {
    assert(lo <= hi && hi <= cord_length(R));

    if (lo == hi)
        return NULL;

    if (lo == 0 && hi == cord_length(R))
        return R;

    // if current node is leaf
    if (R->left == NULL && R->right == NULL) {
        size_t sub_len = hi - lo;
        char *sub_str = (char *)xmalloc(sub_len + 1);
        memcpy(sub_str, R->data + lo, sub_len);
        sub_str[sub_len] = '\0';
        const cord_t *sub_cord = cord_new(sub_str);
        free(sub_str);
        return sub_cord;
    }

    // if current node is not leaf
    size_t len = cord_length(R->left);
    // substring totally in l-subtree
    if (hi <= len) {
        return cord_sub(R->left, lo, hi);
    }
    // substring totally in r-subtree
    if (lo >= len) {
        return cord_sub(R->right, lo - len, hi - len);
    }

    // substring across both l and r subtree
    const cord_t *l_part = cord_sub(R->left, lo, len);
    const cord_t *r_part = cord_sub(R->right, 0, hi - len);
    return cord_join(l_part, r_part);
}
