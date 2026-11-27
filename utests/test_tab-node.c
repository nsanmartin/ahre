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

#include "../src/tab-node.h"

static int
test_get_child_index_of_rejects_null_parent(void) {
    TabNode orphan = (TabNode){0};
    orphan.parent = NULL;

    size_t ix = 999;
    Err err = tab_node_get_child_index_of(&orphan, &ix);
    utest_assert(err != Ok, fail);
    return 0;
fail:
    return 1;
}

static int
test_get_child_index_of_rejects_non_child_pointer(void) {
    ArlOf(TabNode) childs = {0};
    TabNode parent = (TabNode){0};
    parent.childs = &childs;

    TabNode c0 = (TabNode){0};
    c0.parent = &parent;
    TabNode c1 = (TabNode){0};
    c1.parent = &parent;
    utest_assert(arl_of_tab_node_append(&childs, &c0) == Ok, fail);
    utest_assert(arl_of_tab_node_append(&childs, &c1) == Ok, fail);

    /* Unrelated node claiming `parent` as its parent, but not stored in `childs`. */
    TabNode outsider = (TabNode){0};
    outsider.parent = &parent;

    size_t ix = SIZE_MAX;
    Err err = tab_node_get_child_index_of(&outsider, &ix);
    utest_assert(err != Ok, fail);

    arlfn(TabNode, clean)(&childs);
    return 0;
fail:
    arlfn(TabNode, clean)(&childs);
    return 1;
}

static int
test_set_as_current_does_not_corrupt_on_invalid_parent_link(void) {
    ArlOf(TabNode) root_childs = {0};
    TabNode root = (TabNode){0};
    root.childs = &root_childs;
    root.current_ix = 0;

    TabNode child = (TabNode){0};
    child.current_ix = 0;
    utest_assert(arl_of_tab_node_append(&root_childs, &child) == Ok, fail);

    /* `child` is not actually in `root_childs` (it was copied by value on append),
     * so looking up `&child` in `root.childs` should fail without mutating `root.current_ix`. */
    child.parent = &root;
    size_t prev_root_ix = root.current_ix;

    Err err = tab_node_set_as_current(&child);
    utest_assert(err != Ok, fail);
    utest_assert(root.current_ix == prev_root_ix, fail);

    arlfn(TabNode, clean)(&root_childs);
    return 0;
fail:
    arlfn(TabNode, clean)(&root_childs);
    return 1;
}

static int
test_current_node_ix_handles_node_with_null_childs(void) {
    TabNode leaf = (TabNode){0};
    leaf.childs = NULL;
    leaf.current_ix = 0;

    size_t ix = 0;
    Err err = tab_node_current_node_ix(&leaf, &ix);
    utest_assert(err != Ok, fail);
    return 0;
fail:
    return 1;
}

int
main(void) {
    print_running_test(__FILE__);
    int errors
        = test_get_child_index_of_rejects_null_parent()
        + test_get_child_index_of_rejects_non_child_pointer()
        + test_set_as_current_does_not_corrupt_on_invalid_parent_link()
        + test_current_node_ix_handles_node_with_null_childs()
        ;
    print_test_result(errors);
}
