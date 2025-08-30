# Todo Items 

[] Put function for handling markdown in a function so it can be used by a thread
[] Create 5 threads and have them go through the files asynchronously
[] Add custom markdown syntax 

# Notes to Self

Maybe this could be used for specifying a row layout. The line with nothing but 3 hyphens indicates that there should be 3 rows.
```
---
_
Row 1 contents
_ 

_
Row 2 contents
_ 

_
Row 3 contents
_
---
```

Maybe this could be used for specifying a column layout:
```
|||
|
Row 1 contents
| 

|
Row 2 contents
| 

|
Row 3 contents
|
|||
```

Joplin deflist syntax. Maybe hold 2 lines in memory at all times, the current line and the next line. Check if the next line starts with colon.
word
: definition

Maybe this could be the formatting for deflist with only 1 item
$word: definition

And this could be the formatting for a deflist with 1+ items
$$$
deflistTerm1: definition

$$$

