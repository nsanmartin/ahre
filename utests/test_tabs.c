/* Copyright (C) 2026 Nicolas San Martin

This file is part of ahre.

ahre is free software; you can redistribute it and/or modify it under
the terms of the GNU General Public License as published by the Free
Software Foundation; either version 3, or (at your option) any later
version.

ahre is distributed in the hope that it will be useful, but WITHOUT ANY
WARRANTY; without even the implied warranty of MERCHANTABILITY or
FITNESS FOR A PARTICULAR PURPOSE.  See the GNU General Public License
for more details.

You should have received a copy of the GNU General Public License
along with ahre; see the file LICENSE or see
<https://www.gnu.org/licenses/>.  */

#include <utests.h>

#include <stddef.h>
#include <stdint.h>

#include "../src/tabs.h"


static TabNode
make_node(ArlOf(TabNode)* childs, TabNode* parent) {
    TabNode n = (TabNode){0};
    n.childs = childs;
    n.parent = parent;
    n.current_ix = childs ? childs->len : 0;
    return n;
}


static int
test_tablist_range_curr_end_overwrites_beg(void) {
    /* Setup a session/tablist with 3 nodes: tab 0 (root) -> child0 -> child1 */
    ArlOf(TabNode) c1_childs = {0};
    TabNode c1 = make_node(&c1_childs, NULL);

    ArlOf(TabNode) c0_childs = {0};
    utest_assert(arl_of_tab_node_append(&c0_childs, &c1) == Ok, fail_c0);
    TabNode c0 = make_node(&c0_childs, NULL);
    arlfn(TabNode, at)(&c0_childs, 0)->parent = &c0;
    c0.current_ix = 0; /* current node is c1 (global ix 2) */

    ArlOf(TabNode) root_childs = {0};
    utest_assert(arl_of_tab_node_append(&root_childs, &c0) == Ok, fail_root);
    TabNode root = make_node(&root_childs, NULL);
    arlfn(TabNode, at)(&root_childs, 0)->parent = &root;
    root.current_ix = 0; /* current node is c1 (global ix 2) */

    TabList tl = (TabList){0};
    utest_assert(tablist_append_move_tree(&tl, &root) == Ok, fail_tl);
    tl.current_tab = 0;

    /* Range: beg = 0 (range_addr_beg_tag), end = . (range_addr_curr_tag, ix 2) */
    RangeParse rp = (RangeParse){0};
    rp.beg.tag   = range_addr_beg_tag;
    rp.beg.delta = 0;
    rp.end.tag   = range_addr_curr_tag;
    rp.end.delta = 0;

    Range r = (Range){0};
    Err err = tablist_range_from_parsed_range(&tl, &rp, &r);
    utest_assert(err == Ok, fail_tl);

    /* Bug in tablist_range_from_parsed_range: case range_addr_curr_tag writes to
     * &r->beg instead of &r->end (and ignores p->end.delta).
     * Expected: r.beg == 0, r.end == 3 (or 2 depending on inclusivity). */
    utest_assert(r.beg == 0, fail_tl);
    utest_assert(r.end > r.beg, fail_tl);

    tablist_cleanup(&tl);
    return 0;
fail_tl:
    tablist_cleanup(&tl);
    return 1;
fail_root:
    arlfn(TabNode, clean)(&root_childs);
    return 1;
fail_c0:
    arlfn(TabNode, clean)(&c0_childs);
    return 1;
}


static int
test_tablist_range_underflow_wraps_size_t(void) {
    ArlOf(TabNode) root_childs = {0};
    TabNode root = make_node(&root_childs, NULL);

    TabList tl = (TabList){0};
    utest_assert(tablist_append_move_tree(&tl, &root) == Ok, fail);
    tl.current_tab = 0;

    /* Negative delta larger than current node index (0 + (-5)) underflows size_t */
    RangeParse rp = (RangeParse){0};
    rp.beg.tag   = range_addr_curr_tag;
    rp.beg.delta = -5;
    rp.end.tag   = range_addr_none_tag;

    Range r = (Range){0};
    Err err = tablist_range_from_parsed_range(&tl, &rp, &r);
    utest_assert(err != Ok, fail);

    tablist_cleanup(&tl);
    return 0;
fail:
    tablist_cleanup(&tl);
    return 1;
}


static int
test_tablist_move_to_node_ix_out_of_bounds(void) {
    ArlOf(TabNode) root_childs = {0};
    TabNode root = make_node(&root_childs, NULL);

    TabList tl = (TabList){0};
    utest_assert(tablist_append_move_tree(&tl, &root) == Ok, fail);
    tl.current_tab = 0;

    /* Only index 0 exists; moving to index 1 must fail cleanly */
    Err err = tablist_move_to_node_ix(&tl, 1);
    utest_assert(err != Ok, fail);

    tablist_cleanup(&tl);
    return 0;
fail:
    tablist_cleanup(&tl);
    return 1;
}


static int
test_tablist_current_tab_bounds_check(void) {
    ArlOf(TabNode) root_childs = {0};
    TabNode root = make_node(&root_childs, NULL);

    TabList tl = (TabList){0};
    utest_assert(tablist_append_move_tree(&tl, &root) == Ok, fail);
    tl.current_tab = 99; /* Out of bounds */

    TabNode* out = NULL;
    Err err = tablist_current_tab(&tl, &out);
    utest_assert(err != Ok, fail);

    size_t ix = 0;
    err = tablist_current_node_ix(&tl, &ix);
    utest_assert(err != Ok, fail);

    tablist_cleanup(&tl);
    return 0;
fail:
    tablist_cleanup(&tl);
    return 1;
}


int
main(void) {
    print_running_test(__FILE__);
    int errors
        = test_tablist_range_curr_end_overwrites_beg()
        + test_tablist_range_underflow_wraps_size_t()
        + test_tablist_move_to_node_ix_out_of_bounds()
        + test_tablist_current_tab_bounds_check()
        ;
    print_test_result(errors);
}
