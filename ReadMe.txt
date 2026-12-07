PROJECT : Shell with NLP

HOW TO RUN
    g++ My_Shell.cpp -o myshell
    ./myshell        (run it from the folder which has DataBase.txt)

    -> type normal commands like  ls | wc -l
    -> or start with 'ask' and type normal english like  ask go to src
    -> type  exit  to quit


1) SHELL
    (*) Assumptions
        -> All characters lowercase
        -> Spaces between every word (ls | wc , not ls|wc)
        -> Only implemented > , >> , < , | , || , &&
        -> No quotes, no ; , no * expansion, no background jobs (&)

    (*) Idea / Logic
        -> Tokenize the command given into 'words'
        -> Then according to the precedence of the operators implemented, break the words down

            Level 1 (tightest)    < > >>      a filename to one command
            Level 2               |           commands into a pipeline
            Level 3 (loosest)     && ||       pipelines into a conditional list

        -> Initially we stop at && , || and get a partition
            Ex :- c1 >> f1 | c2 | c3 && c4 && c5
                p1 : c1 >> f1 | c2 | c3
                p2 : c4
                p3 : c5

        -> After we get a partition we break it down using '|' (pipes)
            p1 gives  c'1 : c1 >> f1 ,  c'2 : c2 ,  c'3 : c3

        -> Then we get the smallest executable commands (basic command + >, >>, <)
        -> For every smallest command we fork, connect the correct pipe ends using dup2
           and execute it using execvp (we use execvp and not execlp since we dont know
           the number of arguments beforehand)

        -> cd is a special case
            cd cant be done in the child, since the child would change its own directory
            and then die. So cd is handled by the shell itself using chdir(), no fork.
            (because of this cd inside a pipe does nothing)

        -> Redirects are handled inside the child just before exec
            >   open with O_TRUNC  and dup2 on stdout (1)
            >>  open with O_APPEND and dup2 on stdout (1)
            <   open with O_RDONLY and dup2 on stdin  (0)
            the redirect words are removed, only the left over words go to execvp

        -> Pipes
            For n '|' we create n pipes. Every child closes EVERY pipe end after dup2,
            and the parent closes the ends a command was using before the next fork.
            This is important, if some write end stays open then the reader never
            gets EOF and hangs.
            first command  -> only stdout joined to a pipe
            middle command -> both stdin and stdout joined
            last command   -> only stdin joined

        -> Exit status and && , ||
            We keep track of the exit status of each partition (for a pipeline it is the
            status of the last command) and use it for the next connective
            a && b  : b runs only if a succeeded
            a || b  : b runs only if a failed

        -> **
            Now here i have implemented the sequential idea Sir told me for pipes like
                Ex :- c1 | c2 | c3

                    here I execute c1, wait for its ending, then execute c2, wait for c2 to
                    complete and then execute c3

            ** There is a problem here if the pipe buffer becomes full, I havent taken care
            of it so this is also an edge case **
            (a pipe holds around 64 KB, if c1 writes more than that it blocks since nobody
            is reading yet, and since we are waiting for c1 to end, it hangs forever)
            This problem wont appear if we start all of c1,c2,c3 together and then wait for
            all of them, but since i am using the sequential idea this problem will appear
            (EDGE CASE)

        -> And this way we get the job done

    (*) Known Limitations
        -> Pipe buffer edge case (explained above)
        -> cd inside a pipe has no effect
        -> No quotes, no ; , no * expansion, no background jobs
        -> Empty commands like  && ls  or  ls | | wc  are not handled


2) NLP
    (*) Assumptions
        -> Starts with ('ask') and then normal English
        -> All lowercase letters
        -> The words should be in the same order and with the same filler words as in the
           DataBase (matching is word by word, so  go to src  works but  move to src  doesnt
           unless it is in the DataBase)

    (*) Idea / Logic
        -> I have created a DataBase (DataBase.txt) which stores all the sentences and the
           commands related to these sentences, one per line

                sentence -> command
                go to {dir} -> cd {dir}
                show first {n} lines of {file} -> head -n {n} {file}

           lines which are empty or start with # are skipped
           each line is split at the FIRST " -> "
           {dir} , {file} , {n} etc are slots, they are just labels for "one word goes here"

        -> The DataBase is loaded at the start of the shell into vector<vector<string>>
           where [i][0] is the sentence and [i][1] is the command

        -> Matching is done position by position
            (i)   sentence typed by the user and the stored sentence must have the same
                  number of words
            (ii)  a normal word must match exactly
            (iii) a {slot} matches whatever word is there, and we remember it
                  Ex :- user : go to src     stored : go to {dir}     so  {dir} = src
            (iv)  after a full match we fill the slots in the stored command using text
                  replacement, so slots inside a word like ./{file} or *.{ext} also work
                  Ex :- cd {dir}  ->  cd src

        -> We search the DataBase from the BOTTOM to the TOP
            Learned rows are always added at the bottom, so they are checked first and
            a learned correction always beats an old wrong row.
            Because of this a specific row (go to root -> cd /) should be written BELOW a
            general row (go to {dir} -> cd {dir}) in the file.

        -> After this there are 2 cases
            (i)  the command got matched
                 it shows the command and asks "Is This the Command You Wanted (Yes / No)"
                 Yes -> the command is executed like it was typed normally
                 No  -> goes to case (ii)
            (ii) the command isnt matched
                 it asks "what do u mean" so the user types the actual command
                 the pair  sentence -> command  is appended to DataBase.txt (and also saved in
                 memory), so it works next time even after restarting the shell
                 then the command typed is executed

        -> Since every command is shown and confirmed before it runs, dangerous commands
           in the DataBase (rm etc) wont run by mistake

        -> The path of DataBase.txt is stored as an absolute path at the start, so after
           a cd the learned rows still go into the correct file

    (*) Known Limitations
        -> Matching is case sensitive
        -> {n} is not checked to be a number
        -> A slot takes only one word (so no multi word text like write {text} to {file})
        -> Learned sentences are stored word for word, they dont generalize
           (show me the files is learned, show me the docs is not)


3) FILES
    My_Shell.cpp   -> the whole shell
    DataBase.txt   -> english sentence to command rules
    README.md      -> documentation