// tests/final/test_final.cpp — YOUR TEST SUITE (spec §8).
//
// You need at least 20 tests. The 8 examples below are given and count:
//   Memory  (4): heap, lru, bst, ctx
//   Policy  (2): pol x2
//   Skills  (2): graph, index
// Write at least 12 more of your own, covering the list in spec §8.
// Name tests <area>_<what> with the areas heap, lru, bst, ctx, pol, graph,
// index, so the summary groups them.
//
//   ./build/test_final              run everything
//   ./build/test_final lru_         only tests whose names start with lru_
//   ./build/test_final =lru_evicts_least_recently_used    one test, exactly
//   ./build/test_final --list       list test names
//
// If a sanitizer error (ASan/UBSan) aborts the run, the tests after it do
// not run: rerun the failing test alone with =its_name and read the FIRST
// stack frame that is in your own file.
//
// CHECK_EQ(a, b) prints both values when it fails (vectors too), so prefer
// it over CHECK(a == b).
//
// Helpers you can use (tests/test_helpers.h): TempDir, write_text,
// write_skill, FixedPolicy, ScriptedConfirmer, LinesInput, StringOutput,
// parse_ok, args1. ManualClock is in policy/policy.h.

#include "../mini_test.h"
#include "../test_helpers.h"

#include "memory/context_builder.h"
#include "memory/memory_index.h"
#include "memory/memory_store.h"
#include "policy/policies.h"
#include "policy/policy_chain.h"
#include "skills/dep_graph.h"
#include "skills/skill_catalog.h"
#include "skills/skill_index.h"
#include "util/lru_cache.h"
#include "util/min_heap.h"

#include <cstdint>
#include <memory>
#include <string>
#include <utility>
#include <vector>
//
#include <iostream>
#include <algorithm>
#include <random>
#include <chrono>

// =========================================================================
// Memory — 4 examples
// =========================================================================

// Example 1 (heap): items come back smallest first, duplicates included.
TEST(heap_pops_in_order) {
    MinHeap<int> h;
    for (int x : {5, 1, 4, 1, 3}) h.push(x);
    CHECK_EQ(h.size(), std::size_t{5});
    CHECK_EQ(h.top(), 1);
    std::vector<int> got;
    while (!h.empty()) got.push_back(h.pop());
    CHECK_EQ(got, (std::vector<int>{1, 1, 3, 4, 5}));
}
// Example 1 (heap): check top_k (k = 10) against full sort on random 100k data and print time
TEST(heap_100000_top_k_k_is_10_time) {
    std::vector<std::uint64_t> ids;
    for (std::uint64_t id = 1; id < 100001; id++){
        ids.push_back(id);
    }
    std::mt19937 g(1111);
    std::shuffle(ids.begin(), ids.end(), g);
    std::vector<std::uint64_t> copy = ids;
    auto time_prev_sort = std::chrono::steady_clock::now();
    std::sort(copy.rbegin(), copy.rend());
    auto time_after_sort = std::chrono::steady_clock::now();
    std::vector<std::uint64_t> copy2(copy.begin(), copy.begin() + 10);
    auto time_prev_top_k = std::chrono::steady_clock::now();
    CHECK_EQ(top_k((ids), 10 ), copy2);
    auto time_after_top_k = std::chrono::steady_clock::now();
    std::cout << "time for sorting 100,000 (in milliseconds): " << 
    (std::chrono::duration_cast<std::chrono::duration<double, std::milli>>(time_after_sort - time_prev_sort).count())
    << std::endl;

    std::cout << "time for top_k for k = 10 (in milliseconds): " << 
    std::chrono::duration_cast<std::chrono::duration<double, std::milli>>(time_after_top_k - time_prev_top_k).count()
    << std::endl;



}


// Example 1 (heap): top_k with on empty and full vectors with k = 0 or k = 6 (n = 5).
TEST(heap_top_k_is_zero_and_greater_than_n) {
    CHECK_EQ(top_k((std::vector<int>{5, 1, 4, 1, 3}), 0 ), (std::vector<int>{}));
    CHECK_EQ(top_k((std::vector<int>{}), 6), (std::vector<int>{}));
    CHECK_EQ(top_k((std::vector<int>{5, 1, 4, 1, 3}), 6 ), (std::vector<int>{5, 4, 3, 1, 1}));
}

// Example 1 (heap): no items in heap, so top and pop functions throw errors.
TEST(heap_pop_and_top_on_empty) {
    MinHeap<int> h;
    bool throws_top = false;
    bool throws_pop = false;

    try {
        h.top();
    } catch(const std::out_of_range&) {
        throws_top = true;
    }
    try {
        h.pop();
    } catch(const std::out_of_range&) {
        throws_pop = true;
    }
    CHECK(throws_pop);
    CHECK(throws_top);
}




// Example 2 (lru): the least recently USED entry is evicted, and get()
// counts as a use.
TEST(lru_evicts_least_recently_used) {
    LruCache<std::string, int> c(2);
    c.put("a", 1);
    c.put("b", 2);
    REQUIRE(c.get("a") != nullptr);   // "a" is now the most recent
    c.put("c", 3);                    // full: "b" must go
    CHECK(c.contains("a"));
    CHECK(!c.contains("b"));
    CHECK_EQ(c.keys_mru_to_lru(), (std::vector<std::string>{"c", "a"}));
    CHECK_EQ(c.stats().evictions, std::size_t{1});
}
// Example 2 (lru): the least recently USED entry is evicted, and get()
// counts as a use.
TEST(lru_put_capacity_erase_middle_node_and_tail_hit_and_eviction_count) {
    // Tests put
    LruCache<std::string, int> c(2);
    c.put("a", 1);
    c.put("b", 2);
    c.put("a", 3);
    REQUIRE(c.get("a") != nullptr);
    CHECK_EQ(*c.get("a"), 3);
    CHECK_EQ(c.size(), std::size_t{2});
    CHECK_EQ(c.keys_mru_to_lru(), (std::vector<std::string>{"a", "b"}));
    CHECK_EQ(c.stats().evictions, std::size_t{0});

    //Tests capacity = 0
    LruCache<std::string, int> d(0);
    d.put("a", 1);
    d.put("b", 2);
    d.put("c", 3);
    REQUIRE(d.get("a") == nullptr);
    REQUIRE(d.get("b") == nullptr);
    REQUIRE(d.get("c") == nullptr);
    CHECK(!d.contains("a"));
    CHECK(!d.contains("b"));
    CHECK(!d.contains("c"));
    CHECK_EQ(d.size(), std::size_t{0});

    //Tests capacity = 1
    LruCache<std::string, int> e(1);
    e.put("a", 1);
    e.put("b", 2);
    e.put("c", 3);
    REQUIRE(e.get("a") == nullptr);
    REQUIRE(e.get("b") == nullptr);
    REQUIRE(e.get("c") != nullptr);
    CHECK(!e.contains("a"));
    CHECK(!e.contains("b"));
    CHECK(e.contains("c"));
    CHECK_EQ(*e.get("c"), 3);
    CHECK_EQ(e.keys_mru_to_lru(), (std::vector<std::string>{"c"}));
    CHECK_EQ(e.size(), std::size_t{1});
    CHECK_EQ(e.stats().evictions, std::size_t{2});

    //Tests erase of the head, middle, and tail
    LruCache<std::string, int> f(5);
    f.put("a", 1);
    f.put("b", 2);
    f.put("c", 3);
    f.put("d", 4);
    f.put("e", 5);
    REQUIRE(f.erase("e") == true);
    CHECK(!f.contains("e"));
    CHECK_EQ(f.keys_mru_to_lru(), (std::vector<std::string>{"d", "c", "b", "a"}));
    CHECK_EQ(f.stats().evictions, std::size_t{0});
    CHECK_EQ(f.size(), std::size_t{4});
    REQUIRE(f.erase("c") == true);
    CHECK(!f.contains("c"));
    CHECK_EQ(f.keys_mru_to_lru(), (std::vector<std::string>{"d", "b", "a"}));
    CHECK_EQ(f.stats().evictions, std::size_t{0});
    CHECK_EQ(f.size(), std::size_t{3});
    REQUIRE(f.erase("a") == true);
    CHECK(!f.contains("a"));
    CHECK_EQ(f.keys_mru_to_lru(), (std::vector<std::string>{"d", "b"}));
    CHECK_EQ(f.stats().evictions, std::size_t{0});
    CHECK_EQ(f.size(), std::size_t{2});

    // Test the hit and miss and eviction count
    LruCache<std::string, int> g(2);
    g.put("a", 1);
    g.put("b", 2);
    REQUIRE(g.get("a") != nullptr);
    CHECK_EQ(g.stats().hits, std::size_t{1});
    REQUIRE(g.get("c") == nullptr);
    CHECK_EQ(g.stats().misses, std::size_t{1});
    CHECK_EQ(g.stats().evictions, std::size_t{0});
    g.put("c", 3);   // full, b must go
    CHECK_EQ(g.stats().evictions, std::size_t{1});
    REQUIRE(g.get("c") != nullptr);
    CHECK_EQ(g.stats().misses, std::size_t{1});
    CHECK_EQ(g.stats().hits, std::size_t{2});
}

// Example 3 (bst): removing a node with two children keeps the tree sorted,
// keeps every other record, and lowers size() by exactly one.
TEST(bst_remove_two_children) {
    MemoryIndex t;
    for (std::uint64_t id : {50, 30, 70, 60, 80}) REQUIRE(t.insert(MemoryRecord{id, "m" + std::to_string(id)}));
    REQUIRE(t.remove(70));
    std::vector<std::uint64_t> ids;
    t.for_each_in_order([&](const MemoryRecord& r) { ids.push_back(r.id); });
    CHECK_EQ(ids, (std::vector<std::uint64_t>{30, 50, 60, 80}));
    CHECK(t.find(70) == nullptr);
    REQUIRE(t.find(80) != nullptr);
    CHECK_EQ(t.find(80)->text, std::string("m80"));
    CHECK_EQ(t.size(), std::size_t{4});
}

// Example 5 (bst): removing a node with 0 children keeps the tree sorted,
// keeps every other record, and lowers size() by exactly one.
TEST(bst_remove_no_child) {
    MemoryIndex t;
    for (std::uint64_t id : {50, 30, 70, 60, 80}) REQUIRE(t.insert(MemoryRecord{id, "m" + std::to_string(id)}));
    REQUIRE(t.remove(30));
    std::vector<std::uint64_t> ids;
    t.for_each_in_order([&](const MemoryRecord& r) { ids.push_back(r.id); });
    CHECK_EQ(ids, (std::vector<std::uint64_t>{50, 60, 70, 80}));
    CHECK(t.find(30) == nullptr);
    CHECK_EQ(t.size(), std::size_t{4});
}

// Example 6 (bst): removing a node with one child keeps the tree sorted, rejects duplicate node inserts, and gives the accurate height, 
// keeps every other record, and lowers size() by exactly one.
TEST(bst_remove_one_child_and_duplicate_and_height) {
    MemoryIndex t;
    for (std::uint64_t id : {50, 70, 60, 80}) REQUIRE(t.insert(MemoryRecord{id, "m" + std::to_string(id)}));
    REQUIRE(t.remove(50));
    REQUIRE(!t.insert(MemoryRecord{70, "m" + std::to_string(70)}));
    std::vector<std::uint64_t> ids;
    t.for_each_in_order([&](const MemoryRecord& r) { ids.push_back(r.id); });
    CHECK_EQ(ids, (std::vector<std::uint64_t>{60, 70, 80}));
    CHECK(t.find(50) == nullptr);
    REQUIRE(t.find(60) != nullptr);
    CHECK_EQ(t.find(60)->text, std::string("m60"));
    CHECK_EQ(t.size(), std::size_t{3});
    CHECK_EQ(t.height(), std::size_t{2});
}

// Example 7 (bst): prints the accurate height, 
// for both a shuffled and in-order tree of size 1000, starting with value 1 and ending with value 1000.
TEST(bst_height_1000_in_order_and_shuffled) {
    MemoryIndex t;
    std::vector<std::uint64_t> ids;
    for (std::uint64_t id = 1; id < 1001; id++){
        ids.push_back(id);
    }
    std::mt19937 g(82);
    std::shuffle(ids.begin(), ids.end(), g);

    for (const auto&i : ids){
        REQUIRE(t.insert(MemoryRecord{i, "m" + std::to_string(i)}));
    }
    std::cout << "height shuffled: " << t.height() << std::endl;
    CHECK(t.height() < std::size_t{50}); 


    MemoryIndex u;
    for (std::uint64_t id = 1; id < 1001; id++){
        REQUIRE(u.insert(MemoryRecord{id, "m" + std::to_string(id)}));
    }
    //std::vector<std::uint64_t> ids;


    std::cout << "height in order: " << u.height() << std::endl;
    CHECK_EQ(u.height(), std::size_t{1000});
}



// Example 4 (ctx): the worked example in spec §4.4.
TEST(ctx_spec_example) {
    std::vector<ContextItem> items{
        {Role::System, 10, false},     // 0  protected
        {Role::User, 10, false},       // 1
        {Role::Assistant, 10, false},  // 2  dropped 3rd (oldest assistant)
        {Role::Tool, 10, false},       // 3  dropped 1st
        {Role::Assistant, 10, false},  // 4
        {Role::Tool, 10, false},       // 5  dropped 2nd
        {Role::User, 10, false},       // 6  recent: protected
        {Role::Assistant, 10, false}}; // 7  recent: protected
    ContextPlan p = select_context(items, 50, 2);
    CHECK_EQ(p.keep, (std::vector<std::size_t>{0, 1, 4, 6, 7}));
    CHECK_EQ(p.total_tokens, std::size_t{50});
    CHECK(!p.over_budget);
}

TEST(ctx_pinned_survive_and_over_budget_set){
    std::vector<ContextItem> items{
        {Role::System, 10, false},     // 0  protected
        {Role::User, 10, false},       // 1  dropped
        {Role::Assistant, 10, true},  // 2  pinned
        {Role::Tool, 10, true},       // 3  pinned
        {Role::Assistant, 10, true},  // 4  pinned
        {Role::Tool, 10, true},       // 5  pinned
        {Role::User, 10, false},       // 6  recent: protected
        {Role::Assistant, 10, false}}; // 7  recent: protected
    ContextPlan p = select_context(items, 50, 2);
    CHECK_EQ(p.keep, (std::vector<std::size_t>{0, 2, 3, 4, 5, 6, 7}));
    CHECK_EQ(p.total_tokens, std::size_t{70});  
    CHECK(p.over_budget);  // despite dropping 1 item, because 3 items are protected
                           // and 4 items are pinned (giving total_tokens count as 70).
                           // since our budget is 50, we are over the budget by 20.

}


// =========================================================================
// Policy — 2 examples
// =========================================================================

// Example 5 (pol): the sliding window. A request exactly `window` seconds
// after an allowed one no longer counts it.
TEST(pol_rate_limit_window_boundary) {
    ManualClock clock(100);
    RateLimitPolicy p(2, 10.0, clock);   // at most 2 per 10 s
    CommandRequest req;
    req.program = "ls";
    CHECK(p.evaluate(req).kind == Decision::Kind::Allow);   // t = 100
    clock.advance(1);
    CHECK(p.evaluate(req).kind == Decision::Kind::Allow);   // t = 101
    clock.advance(1);
    CHECK(p.evaluate(req).kind == Decision::Kind::Deny);    // t = 102: two in the window
    clock.advance(8);
    CHECK(p.evaluate(req).kind == Decision::Kind::Allow);   // t = 110: 100 has left (110 - 100 = 10)
    CHECK(p.tracked() <= 2u);
}

// Example 6 (pol): first Deny wins and later policies are not asked; with no
// Deny, the FIRST Ask is returned unchanged.
TEST(pol_chain_first_deny_stops_first_ask_wins) {
    auto ask1 = std::make_unique<FixedPolicy>(Decision::Kind::Ask, "ask1");
    auto ask2 = std::make_unique<FixedPolicy>(Decision::Kind::Ask, "ask2");
    PolicyChain chain;
    REQUIRE(chain.add(std::make_unique<FixedPolicy>(Decision::Kind::Allow, "ok")));
    REQUIRE(chain.add(std::move(ask1)));
    REQUIRE(chain.add(std::move(ask2)));
    CommandRequest req;
    req.program = "git";
    Decision d = chain.evaluate(req);
    CHECK(d.kind == Decision::Kind::Ask);
    CHECK_EQ(d.policy, std::string("ask1"));

    auto deny = std::make_unique<FixedPolicy>(Decision::Kind::Deny, "no");
    auto after = std::make_unique<FixedPolicy>(Decision::Kind::Allow, "after");
    FixedPolicy* after_ptr = after.get();   // still valid: the chain owns it now
    REQUIRE(chain.add(std::move(deny)));
    REQUIRE(chain.add(std::move(after)));
    d = chain.evaluate(req);
    CHECK(d.kind == Decision::Kind::Deny);
    CHECK_EQ(d.policy, std::string("no"));
    CHECK_EQ(after_ptr->calls, 0);     // never evaluated: the chain stopped at the Deny
}

// Example 6 (pol): checks every policies allow/deny/ask cases 
// (except for RateLimitPolicy because it was given above by professor) 
// and the nested chain
TEST(pol_chain_allow_deny_ask_case_and_nested_chain) {

    CommandRequest req;
    AllowlistPolicy allow({"santa", "christmas"});
    req.program = "git";
    Decision d = allow.evaluate(req);
    CHECK(d.kind == Decision::Kind::Deny);
    CHECK_EQ(d.policy, std::string("allowlist"));
    req.program = "santa";
    Decision e = allow.evaluate(req);
    CHECK(e.kind == Decision::Kind::Allow);
    CHECK_EQ(e.policy, std::string("allowlist"));


    ArgumentPatternPolicy arg({";", ")"});
    req.program = ":";
    Decision f = arg.evaluate(req);
    CHECK(f.kind == Decision::Kind::Allow);
    CHECK_EQ(f.policy, std::string("patterns"));
    req.program = ";";
    Decision g = arg.evaluate(req);
    CHECK(g.kind == Decision::Kind::Deny);
    CHECK_EQ(g.policy, std::string("patterns"));

    ConfirmPolicy cmd({"santa", "christmas"});
    req.program = "git";
    Decision h = cmd.evaluate(req);
    CHECK(h.kind == Decision::Kind::Allow);
    CHECK_EQ(h.policy, std::string("confirm"));
    req.program = "santa";
    Decision i = cmd.evaluate(req);
    CHECK(i.kind == Decision::Kind::Ask);
    CHECK_EQ(i.policy, std::string("confirm"));



    auto insideChain = std::make_unique<PolicyChain>();
    REQUIRE(insideChain-> add(std::make_unique<FixedPolicy>(Decision::Kind::Deny, "no")));
    
    PolicyChain outsideChain;
    REQUIRE(outsideChain.add(std::make_unique<FixedPolicy>(Decision::Kind::Allow, "yes")));
    REQUIRE(outsideChain.add(std::move(insideChain)));

    Decision j = outsideChain.evaluate(req);
    CHECK(j.kind == Decision::Kind::Deny);
    CHECK_EQ(j.policy, std::string("no"));
}

// =========================================================================
// Skills — 2 examples
// =========================================================================

// Example 7 (graph): post-order load order, and a cycle message that lists
// only the nodes still on the DFS path (b is already finished).
TEST(graph_order_and_cycle_message) {
    DepGraph g;
    for (const char* n : {"a", "b", "c", "d"}) g.add_node(n);
    g.add_edge("a", "b");   // a requires b
    g.add_edge("a", "c");
    g.add_edge("b", "d");
    g.add_edge("c", "d");   // diamond: d is reached twice, but it is not a cycle
    std::vector<std::string> order;
    std::string error;
    REQUIRE(g.order_from("a", &order, &error));
    CHECK_EQ(order, (std::vector<std::string>{"d", "b", "c", "a"}));

    g.add_edge("c", "a");   // now a -> c -> a is a cycle
    CHECK(!g.order_from("a", &order, &error));
    CHECK_EQ(error, std::string("cycle: a -> c -> a"));
}

// Example 7 (graph): checks the chain, self-loop, and a missing requirement,
// with the error message by missing being: "missing: n (required by m)".
TEST(graph_chain_self_loop_missing) {
    DepGraph g;
    for (const char* n : {"l", "m", "n"}) g.add_node(n);
    g.add_edge("l", "m");   // l requires m
    g.add_edge("m", "n");
    std::vector<std::string> order;
    std::string error;
    REQUIRE(g.order_from("l", &order, &error));
    CHECK_EQ(order, (std::vector<std::string>{"n", "m", "l"}));

    DepGraph h;
    for (const char* n : {"l"}) h.add_node(n);
    h.add_edge("l", "l");   // l requires l

    CHECK(!h.order_from("l", &order, &error));
    CHECK_EQ(error, std::string("cycle: l -> l"));

    DepGraph i;
    for (const char* n : {"l", "m"}) i.add_node(n);
    i.add_edge("l", "m");   // l requires m
    i.add_edge("m", "n");   // m requires n

    CHECK(!i.order_from("l", &order, &error));
    CHECK_EQ(error, std::string("missing: n (required by m)"));

}

// Example 7 (graph): checks the 3 node cycle gives accurate error message and
// the vector list of dependents is accurately given.
TEST(graph_three_node_cycle_and_dependent) {
    DepGraph k;
    for (const char* n : {"l", "m", "n"}) k.add_node(n);
    k.add_edge("l", "m");   // l requires m
    k.add_edge("m", "n");   // m requires n
    k.add_edge("n", "l");   // n requires l
    std::vector<std::string> order;
    std::string error;
    REQUIRE(!k.order_from("l", &order, &error));
    CHECK_EQ(error, std::string("cycle: l -> m -> n -> l"));

    DepGraph t;
    for (const char* n : {"l", "m", "n", "o", "p"}) t.add_node(n);
    t.add_edge("l", "m");   // l requires m
    t.add_edge("m", "n");   // m requires n
    t.add_edge("o", "n");   // o requires n
    t.add_edge("p", "o");   // p requires o

    CHECK_EQ(t.dependents("n"),(std::vector<std::string>{"m", "o", "l", "p"}));
    CHECK_EQ(t.dependents("o"),(std::vector<std::string>{"p"}));
    CHECK_EQ(t.dependents("m"),(std::vector<std::string>{"l"}));
    CHECK_EQ(t.dependents("l"),(std::vector<std::string>{}));
    CHECK_EQ(t.dependents("p"),(std::vector<std::string>{}));

}


// Example 8 (index): rank by number of distinct query words; ties go to the
// smaller doc id.
TEST(index_ranking_and_ties) {
    SkillIndex ix;
    ix.add(0, "format numbers");
    ix.add(1, "csv report with table and numbers");
    ix.add(2, "table format");
    ix.add(3, "unrelated");
    CHECK_EQ(ix.search("csv table numbers", 10), (std::vector<std::size_t>{1, 0, 2}));
    CHECK_EQ(ix.search("format table", 1), (std::vector<std::size_t>{2}));
    REQUIRE(ix.postings("numbers") != nullptr);
    CHECK_EQ(*ix.postings("numbers"), (std::vector<std::size_t>{0, 1}));
}

// Example 8 (index): rank by number of distinct query words; ties go to the
// smaller doc id.
TEST(index_postings_and_print_avg_time) {
    SkillIndex idx;
    idx.add(0, "scuba dooba");
    idx.add(1, "oompa oompa scuba dooba");
    idx.add(2, "duuba dooba dooba");
    idx.add(3, "hoho hoho scuba");
    CHECK_EQ(idx.search("scuba dooba", 10), (std::vector<std::size_t>{0, 1, 2, 3}));
    CHECK_EQ(idx.search("scuba dooba", 1), (std::vector<std::size_t>{0}));
    REQUIRE(idx.postings("scuba") != nullptr);
    REQUIRE(idx.postings("santa") == nullptr);
    CHECK_EQ(*idx.postings("scuba"), (std::vector<std::size_t>{0, 1, 3}));
    CHECK_EQ(*idx.postings("dooba"), (std::vector<std::size_t>{0, 1, 2}));
    CHECK_EQ(*idx.postings("duuba"), (std::vector<std::size_t>{2}));
    CHECK_EQ(*idx.postings("oompa"), (std::vector<std::size_t>{1}));
    CHECK_EQ(*idx.postings("hoho"), (std::vector<std::size_t>{3}));

    // Print times  100, 1,000 and 5,000 generated documents
    std::size_t num[] =  {100,1000,5000};
    std::vector<std::string> docs_word = {"one","two", "three", "four", "five", "six", "seven"};
    std::string query = "one two three";
    int repitition = 25;
    for(const auto& n : num){
        SkillIndex idx_n;
        std::vector<std::string> docs;
        for (std::size_t doc = 0; doc < n; doc++){
            std::string doc_ = docs_word[doc % docs_word.size()] + " " +
                               docs_word[(doc / docs_word.size()) % docs_word.size()];
            docs.push_back(doc_);
            idx_n.add(doc, doc_);
        }

        std::vector<std::size_t> compare1, compare2;
        
        auto time1 = std::chrono::steady_clock::now();
        for (int i = 0; i < repitition; i++){
            compare1 = idx_n.search(query, 5);
        }
        auto time2 = std::chrono::steady_clock::now();

        for (int i = 0; i < repitition; i++){
            compare2 = linear_search(docs, query, 5);
        } 
        auto time3 = std::chrono::steady_clock::now();

        std::cout << "Avg. time (in milliseconds) per query for search, document size: " << n << " : " << std::chrono::duration<double, std::milli>(time2 - time1).count() / repitition << std::endl;
        std::cout << "Avg. time (in milliseconds) per query for LINEAR search, document size: " << n << " : " << std::chrono::duration<double, std::milli>(time3 - time2).count() / repitition << std::endl;
        CHECK_EQ(compare1,compare2);
    }

}


// =========================================================================
// Your tests (at least 12 more). Spec §8 lists what they must cover.
// =========================================================================

int main(int argc, char** argv) { return mt::run_all(argc, argv); }
