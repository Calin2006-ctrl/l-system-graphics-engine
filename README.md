# l-system-graphics-engine
#1 LSYSTEM

I created a structure that I will use as a history for the
UNDO and REDO commands. For redo I deleted everything I gave UNDO from memory so as not to overwrite. I kept in the history all the fields needed to derive.

#2 DERIVATION

p is how many derivations I want to make. I go through the string of characters starting from
the axiom, check character by character to see if it is derivable, if it is not
derivable I keep it as it is in the next string of characters, otherwise
I keep it as its derivative in the next string. Then, I check if I exceed the
allocated capacity (memory) and increase it if so. Finally, I copy
the new string of characters after the derivation through an auxiliary vector (urm) and repeat
the process until I reach p derivations.

#3 LOAD

At first I deleted what I UNDOed from memory because it is UNDO-able
I did the same as in lsystem, but this time I made a structure for
pixels and I kept for each pixel r, g, b in the history.

#3 TURTLE

Again I deleted everything I UNDOed because it is UNDO-able.

I copy to the current index the image that I need to overwrite and I keep
the derivation. Then, for each character of the derivation I check what it is,
if it is F I draw, I convert to Cartesian coordinates from polar coordinates
for x and y in the matrix and I use Bresenham's algorithm to color.

When I encounter + and - I modify the angle and if I find [ or ] I modify the vectors
of the coordinates and the corresponding angle.

#4 SAVE

First I check if I have a loaded image. If yes, I write to the file
the pixels that I saved from the TURTLE or TYPE command later

#5 FONT

Like LOAD and LSYSTEM, I free the memory for REDO.
I remember all the necessary fields, the name of the font that was retained also appears.

#6 TYPE

I free the memory for REDO.
I search the BDF file for the words that delimit ASCII, position and displacement
I convert the word that I want to write to int to check bit by bit what needs to be colored, if it is 1, that is, it needs to be colored I convert to
Cartesian coordinates for the image matrix and draw. Finally I move x and
y to the new cursor position, that is, where I finished drawing, that is, where the next letter starts.

#7 UNDO REDO EXIT

Using the history structure, current_index and maximum_loaded, when
UNDO appears, the index I am at decreases, the position in the history moving back
one. If REDO appears and I am not at the last loaded position and I did not
load anything else between UNDO and REDO, the position in the history changes by one
forward and is displayed at what the redo was done depending on the type retained.
For EXIT the while in which the whole program happens stops with break
and I free all the allocated memory.
