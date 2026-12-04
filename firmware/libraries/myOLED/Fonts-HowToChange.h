In the file 
/src/fonts/allmyfonts,h

uncomment ONLY those fonts you want to use.

Every font takes up memory.

If you tried to include all the fonts, then the target 
cpu would be rejected - out of memory. 

At most include two fonts, and for numbers only possibly
no more than 2.

If a font is commented out (using // ) then they will 
not be loaded or use any memory. 

