# Final Project Design Log
**Author:** Mudassir Mohammed · **P2 code used:** instructor reference · **P3 code used:** instructor reference
**Tools used:** Ubuntu on WSL2 (Windows), GCC 13.3, CMake, with AddressSanitizer + UBSan (the default build) and -DMH_WERROR=ON to catch warnings.  Editor / version control: VS Code; Git and GitHub. AI assistant (Claude): I used Claude as a tutor while writing the code myself. Specifically: explaining how the files are interconnected to each other and which files are used by which other files, explaining concepts like heap sift-up/down, C++ details like lambdas, pointer vs references, explaining compiler, linker, and ASan errors, and reviewing code I wrote by pointing out syntax errors and logical errors with hints (like hand-tracing what the expected code output should look like), not corrected code. I also used it to give me the build and test commands to compile code each time I needed to save, and used it to compare file versions I posted, to check what I uploaded onto GitHub is up-to-date with what I have on my local repo. Additionally, I used it to implement std::chrono::steady_clock::now() since we didn't learn in class. the I used Google to research the functions for each data type like vectors, unordered maps, strings, etc. 

<!-- 700–1,000 words. An argument, not a diary: say what you decided, what
     you rejected, and what evidence backs it up. Paste the numbers your
     tests print. Delete these comments before submitting. -->

## 1. LRU cache: why get and put are O(1)
<!-- List every pointer change in (a) a get() hit on a middle node and
     (b) a put() that evicts. Then argue O(1). -->

## 2. Heap and top_k
<!-- Why is top_k O(n log k)? One measurement against a full sort. -->

## 3. BST height
<!-- Your printed heights for ids 1..1000 inserted in order vs. shuffled.
     Why do sequential ids degenerate the tree, what does it do to find(),
     and what would fix it? -->
In order: 1000, shuffled: 23, sequential ids degenerate the tree because they then become linked list because each node is bigger than its parent node, hence getting insert as the right child, turning the Big-O time complexity for find() from O(H)/ avg: O(logN) into O(N). In my case, you can see how my in-order height is 43 times more than shuffled to see how degenerated they can get. Making them AVL trees would fix it, as it will balance itself after each insert()/remove() by rotating the nodes and make the Big-O time complexity O(logN).
## 4. Three colors in DFS
<!-- Why gray and black must be different. Give a small graph where a
     visited/not-visited DFS would report a cycle that is not there. -->

## 5. Inverted index vs. linear scan
<!-- Your timing table at 100 / 1,000 / 5,000 documents, and what the trend
     shows. -->

| documents | index (ms/query) | linear (ms/query) |
|---|---|---|
| 100 | 0.255203| 0.803153|
| 1,000 | 0.850733| 5.57359|
| 5,000 | 3.83331| 29.3458|

## 6. Threat model
<!-- 3–5 sentences: what does the default policy chain defend against, and
     what does it NOT? (Hint: python3 is on the allowlist.) -->
     The default policy chain uses a check system to assess and navigate different kinds of security risks. It automatically denies any program names that are not explicitly on the allowlist to defend against high-risk shell commands which potentially can otherwise access sensitive commands and or privilaged commands. Additionally ArgumentPattern contains a list of command requests which are dangerous (like rm -rf) and thus it denies programs which match the elements in the list. Finally other checks in place are ConfirmPolicy and RateLimit which respectively require explicit user permission for certain commands on the Confirm list and limits the number of commands within a time-frame to avoid infinite loops and program crashes. But there's still a huge security vulnerability the program fails to see: since python3 is on the allowlist it can run any code because the default policy chain only defends against timing, arguments, and name of commands, not what they are actually doing, such as: installing malware/viruses, rename/delete/transfer/reorganize files without using the rm -rf command in the argument pattern, or access sensitive data (trade secrets/bank/government/health data) even with the default policy chain in place. 

## 7. What I would design differently
The most important thing I would do differently is split up the current test cases i have into more test cases. Like to make them fit into the 20 test cases, I grouped a lot of them together. However, in real life workplace scenarios, its vital to break up the tests and only group similar ones (not just test cases which test the same codefile). This way once you fail a test, you can pinpoint exactly which logic bug you have rather than look in 2-3 different functions.
