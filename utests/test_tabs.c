/* Copyright (C) 2026 Nicolas San Martin

   This file is part of ahre.

   ahre is free software; you can redistribute it and/or modify it
   under the terms of the GNU General Public License as published by
   the Free Software Foundation; either version 3, or (at your option)
   any later version.  …  */

#include <utests.h>
#include <stdlib.h>

#include "../src/tabs.h"
#include "../src/tab-node.h"

/*
 * Helper: build a minimal TabNode.
 * Only `childs` is allocated; `doc` stays NULL.  The functions under
 * test (tab_node_count, tab_node_current_node_ix) do not touch `doc`.
 */
static Err
fake_tab_node_init(TabNode* n, TabNode* parent) {
    *n            = (TabNode){0};
    n->parent     = parent;
    n->childs     = malloc(sizeof *n->childs);
    if (!n->childs) return "test: alloc failure";
    *n->childs    = (ArlOf(TabNode)){0};
    n->current_ix = 0;
    return Ok;
}


static int
test_tablist_append_move_tree_returns_ok_on_success(void) {
    TabList tl = {0};
    TabNode tn;

    Err err = fake_tab_node_init(&tn, NULL);
    utest_assert(err == Ok, fail);

    err = tablist_append_move_tree(&tl, &tn);
    utest_assert(err == Ok, fail);
    utest_assert(tl.tabs.len == 1, fail);

    tablist_cleanup(&tl);
    return 0;
fail:
    return 1;
}


static int
test_tablist_range_from_parsed_range_curr_curr_not_empty(void) {
    TabList tl = {0};
    TabNode tn;

    Err err = fake_tab_node_init(&tn, NULL);
    utest_assert(err == Ok, fail);

    err = arl_of_tab_node_append(&tl.tabs, &tn);
    utest_assert(err == Ok, fail);
    tl.current_tab = 0;

    RangeParse p = {0};
    p.beg.tag   = range_addr_curr_tag;
    p.beg.delta = 0;
    p.end.tag   = range_addr_curr_tag;
    p.end.delta = 0;

    Range r = {0};
    err = tablist_range_from_parsed_range(&tl, &p, &r);
    utest_assert(err == Ok, fail);

    utest_assert(r.beg == 0, fail);
    utest_assert(r.end == 0, fail);

    tablist_cleanup(&tl);
    return 0;
fail:
    return 1;
}


/*
 * Sanity test: tablist_current_node_ix on an empty tab list must
 * report an error (the code returns “no tabs in session”).
 */
static int
test_tablist_current_node_ix_empty_tabs(void) {
    TabList tl = {0};
    size_t  ix = 0;
    Err     err = tablist_current_node_ix(&tl, &ix);
    utest_assert(err != Ok, fail);
    return 0;
fail:
    return 1;
}


/*
 * Sanity test: index computation for a child node inside a tab.
 *   tab
 *    - child   (current_ix = 0)
 * global index of `child` is 1.
 */
static int
test_tablist_current_node_ix_child(void) {
    TabList tl = {0};
    TabNode root, child;

    utest_assert(fake_tab_node_init(&root,  NULL)  == Ok, fail);
    utest_assert(fake_tab_node_init(&child, &root) == Ok, fail);

    utest_assert(arl_of_tab_node_append(root.childs, &child) == Ok, fail);
    root.current_ix = 0;            /* current is the first child */

    utest_assert(arl_of_tab_node_append(&tl.tabs, &root) == Ok, fail);
    tl.current_tab = 0;

    size_t ix = 0;
    Err err = tablist_current_node_ix(&tl, &ix);
    utest_assert(err == Ok, fail);
    utest_assert(ix == 1, fail);

    tablist_cleanup(&tl);
    return 0;
fail:
    return 1;
}


int main(void) {
    print_running_test(__FILE__);
    int errors
        = test_tablist_append_move_tree_returns_ok_on_success()
        + test_tablist_range_from_parsed_range_curr_curr_not_empty()
        + test_tablist_current_node_ix_empty_tabs()
        + test_tablist_current_node_ix_child()
        ;
    print_test_result(errors);
}
