# Final Project Design Log
**Author:** Mudassir Mohammed · **P2 code used:** instructor reference · **P3 code used:** instructor reference
**Tools used:** Ubuntu on WSL2, CMake, Editor: VS Code, GitHub. AI assistant (Claude): I used Claude as a tutor while writing the code myself. It explained concepts like heap sift-up/down, C++ details like lambdas, pointer vs references, explaining compiler, linker, and ASan errors, and reviewing code I wrote by pointing out syntax errors and logical errors with hints (like hand-tracing what the expected code output should look like), not corrected code. I also used it to give me the build and test commands to compile code for each save, to check what I uploaded onto GitHub is up-to-date with what I have on my local repo, to implement std::chrono::steady_clock::now() since we didn't learn in class, and proofread the log for grammar.

## 1. LRU cache: why get and put are O(1)
(a):get(B):
Graph Before:
```
    head_->|       A       |<->|   B  |<->|   C          |<-tail_
           |prev:nullptr   |   |prev:A|   |prev:B        |
           |next:B         |   |next:C|   |next:nullptr  |
```
unlink(B)
A->next = C             
C->prev = A 
push_front(B)
B->prev = nullptr
B->next = head_ // head_ is now A
A->prev = B
head_ = B 
// 6 pointers changed for (a)
Graph After:
```
 head_-> |       B        |<->|   A  |<->|   C          |<-tail_
         |prev:nullptr   |    |prev:B|   |prev:A        |
         |next:A         |    |next:C|   |next:nullptr  |
```
(b):put(D):
Graph Before:
```
    head_->|       A       |<->|   B  |<->|   C         |<-tail_
           |prev:nullptr   |   |prev:A|   |prev:B        |
           |next:B         |   |next:C|   |next:nullptr  |          
```
Node* victim = tail_ //tail_ is C
unlink(C)
     B->next = nullptr
     tail_ = B
map_.erase(key of C)
delete C
stats.evictions++ //increase by count of 1
new Node D (prev = nullptr, next = nullptr)
push_front(D)
   D->prev = nullptr
   D->next = head_ //head_ is now A
   head_->prev = D
   head_ = D
map_.insert({key of D, D})
//6 pointers changed for (b)
Graph After:
```
        head_->|      D       |<->|   A  |<->|      B       |<-tail_
               |prev:nullptr  |   |prev:D|   |prev:A        |
               |next:A        |   |next:B|   |next:nullptr  |          
```

  
Argue O(1): They are both O(1) on average because get() and put() use map_.find()  function which finds the pointers to the node and we don't have to traverse the entire linked list to find where a node is. And then, since we use prev and next pointers for a node directly in the helper functions: unlink() and push_front(), we can directly change a fixed number (6 for above a and b) of next and prev neighboring nodes without having to traverse and change all of the nodes in the list, no matter how many items are the cache. 

## 2. Heap and top_k

Since the heap can only contain k number of items, you can only insert until its size is less than k. So, the heap has a height of log(k), so though we can peek with O(1) time complexity to find the min item, to actually insert/remove a single item will actually require O(log(k)) time complexity and ensure each parent is less than its child node. Because we use sift-up and sift-down to sort and place the min of the heap on the top. And since the loop does this N number of times, the time complexity becomes O(n log (k)). A full sort is O(n log (n)), however since we limit our heap to k, our time-complexity becomes O(n log (k)). This can be seen below: on the same n = 100,000 items, top_k with k = 10 ran 49 times faster compared to a full sort.

time for sorting 100,000 (in milliseconds): 175.037
time for top_k for k = 10 (in milliseconds): 3.55112

## 3. BST height
In order: 1000, shuffled: 23

Sequential ids degenerate the tree into linked list (each node is bigger than parent node), hence getting inserted as the right child, turning the Big-O time complexity for find() from avg: O(logN) into O(N). My in-order height is 43 times more than shuffled, proving how degenerated they can get. Making them AVL trees would fix it, as it will balance itself after each insert()/remove() by rotating the nodes and make the Big-O time complexity O(logN).
## 4. Three colors in DFS
Gray and Black must be different because black nodes are ones you have fully visited (which means their requirement nodes are all visited as well), whereas gray are ones which though they themselves have been visited, their requirement nodes have yet to be visited to mark them as complete. When DFS traversal gets to a node that's gray, it detects a cycle, marks it as an error, and then stops. Whereas when DFS traversal gets to a node that's black, it skips it.
     Graph:  B - -> C -
             ^        |
             |        |
             A -> D <_/
Nodes: A, B, C, D
Edges : (A,B), (B,C), (C, D), (A,D)
Path: A->B->C->D (D marked as gray when touched through C, and since D doesn't point to any nodes, it has been marked as black)
Path 2: A->D (since D is marked as black, it is skipped. But if we didn't have another color to distinguish between fully visited vs. in-progress, it would accidentally mark a cycle which is not there, and mark it as an error.)
             

## 5. Inverted index vs. linear scan


| documents | index (ms/query) | linear (ms/query) |
|---|---|---|
| 100 | 0.255203| 0.803153|
| 1,000 | 0.850733| 5.57359|
| 5,000 | 3.83331| 29.3458|

As we go from 100 documents to 1000 documents, we roughly double the linear-to-index ratio (3.15->6.55). And when we go from 1000 documents to 5000 documents, the ratio doesn't increase as significantly and it levels off (6.55->7.65).
The index time increases because the documents only use 7 words, which increases the probability of them repeating and showing up in more document ids. Hence as we increase the document counts, the document ids which contain a specific word increase as well.


## 6. Threat model
The default policy chain uses a check system to assess and navigate different kinds of security risks. It automatically denies any program names that are not explicitly on the allowlist to defend against high-risk shell commands which potentially can otherwise access sensitive commands and or privileged commands. Additionally ArgumentPattern contains a list of command requests which are dangerous (like rm -rf) and thus it denies programs which match the elements in the list. Finally other checks in place are ConfirmPolicy and RateLimit which respectively require explicit user permission for certain commands on the Confirm list and limit the number of commands within a time-frame to avoid infinite loops and program crashes. But there's still a huge security vulnerability the program fails to see: since python3 is on the allowlist it can run any code because the default policy chain only defends against timing, arguments, and name of commands, not what they are actually doing, such as: installing malware/viruses, rename/delete/transfer/reorganize files without using the rm -rf command in the argument pattern, or access sensitive data even with the default policy chain. 

## 7. What I would design differently
What I would do differently is split up the current test cases I have into more test cases. To make them fit into the 20 test cases, I grouped functions together. However, at work, its vital to have tests for each functions. This way once you fail a test, you can pinpoint exactly where you have a bug rather than look in 2-3 different functions.
