#include <bits/stdc++.h>
// contains all the sycalls of linux like fork(),exec() etc.
#include <unistd.h>
// needed this for PATH_MAX
#include <limits.h>
// needed for wait() and waitpid()
#include <sys/wait.h>
// needed for perror()
#include <cstdio>
// needed this for O_WRONLY | O_CREAT | O_APPEND
#include <fcntl.h>

using namespace std;

// this stores all the sentences to command matching in a file
vector<vector<string>> englishToCmd;
string dbPath;

// defining it
vector<string> tokenize(string &command);

// removes spaces, tabs and \r from both ends of a string
string trim(const string &s)
{
    // find position of first character on the line
    size_t a = s.find_first_not_of(" \t\r");

    // if not found return ""
    if (a == string::npos)
        return "";

    // find position of last character on the line
    size_t b = s.find_last_not_of(" \t\r");

    // return the substring
    return s.substr(a, b - a + 1);
}

// reads the whole database into englishToCmd, returns false if the file can't be opened
void loadDataBase(const string &path)
{
    ifstream in(path);
    if (!in)
    {
        cerr << "Couldn't open " << path << endl;
        return;
    }

    string line;
    while (getline(in, line))
    {
        line = trim(line);
        if (line.empty() || line[0] == '#')
            continue; // skip blank lines and comments

        size_t pos = line.find(" -> "); // split at the FIRST " -> "
        if (pos == string::npos)
            continue; // not a valid line, skip it

        string sentence = trim(line.substr(0, pos));
        string command = trim(line.substr(pos + 4)); // +4 = length of " -> "
        if (sentence.empty() || command.empty())
            continue;

        englishToCmd.push_back({sentence, command});
    }
}

// replaces every 'from' inside s with 'to'
string replaceAll(string s, const string &from, const string &to)
{
    size_t pos = 0;
    while ((pos = s.find(from, pos)) != string::npos)
    {
        s.replace(pos, from.size(), to);
        pos += to.size();
    }
    return s;
}

// matches with every sentence in the DataBase and returns command related to most closest matching sentence
vector<string> dataBaseMatching(vector<string> &words)
{
    // we will be doing position by position matching (its kinda restrictive i know but it is better than guessing)

    // go through every sentence tokenize it and then check for matching
    for (int r = (int)englishToCmd.size() - 1; r >= 0; r--)
    {
        auto &i = englishToCmd[r];
        vector<string> temp = tokenize(i[0]);

        // we use this to keep track of matched slots
        // like {dir} , {fileName} etc
        unordered_map<string, string> m;

        bool matching = true;

        // we only return when we have full matching
        if (words.size() == temp.size())
        {
            for (int j = 0; j < temp.size(); j++)
            {
                if (temp[j] == words[j])
                {
                    continue;
                }
                else if (temp[j][0] == '{')
                {
                    m[temp[j]] = words[j];
                }
                else
                {
                    matching = false;
                    break;
                }
            }
        }
        else
        {
            matching = false;
        }

        // check if matching happened
        if (matching)
        {
            string cmd = i[1];
            // fill the slots by text replacement, so ./{file} and *.{ext} work too
            for (auto &p : m)
            {
                cmd = replaceAll(cmd, p.first, p.second);
            }

            return tokenize(cmd);
        }
    }

    // if no matching return emtpy string
    return {};
}

// joins words with single spaces: {"show","me","files"} -> "show me files"
string join(const vector<string> &w)
{
    string s;
    for (int i = 0; i < w.size(); i++)
    {
        if (i > 0)
            s += " ";
        s += w[i];
    }
    return s;
}

// saves one "sentence -> command" line to the file and to memory
void learnCommand(const string &sentence, const string &cmd)
{
    // remember it now, so it works without restarting the shell
    englishToCmd.push_back({sentence, cmd});

    // ios::app = open for appending at the end of the file
    ofstream out(dbPath, ios::app);
    if (!out)
    {
        cerr << "Couldn't save to " << dbPath << endl;
        return;
    }

    out << sentence << " -> " << cmd << "\n";
}

// this breaks the string at spaces and gives back string of words
vector<string> tokenize(string &command)
{
    vector<string> words;

    int n = command.size();

    // iterator in the string
    int i = 0;

    while (i < n)
    {
        if (command[i] == ' ')
        {
            // if empty skip
            i++;
        }
        else
        {
            // found first char of a word stop and get this word
            string w = "";

            while (i < n && command[i] != ' ')
            {
                w += command[i];
                i++;
            }

            words.push_back(w);
        }
    }

    return words;
}

void executeSmallestCmd(vector<string> &cmd)
{
    // over here we will take care redirects  > f1 , >> f1 , < f1
    // c1 > f1 means overwrite f1 with output of c1
    // c1 >> f1 means append f1 with output of c1
    // c1 < f1 take input from f1

    // c1 >> f1 < f2
    // then executale is just c1 and we take care of >> , <
    vector<string> executable;
    int n = cmd.size();

    // iterator over cmd
    int i = 0;
    while (i < n)
    {
        if (cmd[i] == ">>")
        {
            // open the file and make the stdout point to this file with O_APPEND
            int fd = open(cmd[i + 1].c_str(), O_WRONLY | O_CREAT | O_APPEND, 0644);
            dup2(fd, 1); // stdout -> out.txt
            close(fd);
            i += 2;
        }
        else if (cmd[i] == ">")
        {
            // open the file and make the stdout point to this file
            int fd = open(cmd[i + 1].c_str(), O_WRONLY | O_CREAT | O_TRUNC, 0644);
            dup2(fd, 1); // stdout -> out.txt
            close(fd);
            i += 2;
        }
        else if (cmd[i] == "<")
        {
            // open the file and make the stdin point to this file
            int fd = open(cmd[i + 1].c_str(), O_RDONLY);
            dup2(fd, 0); // stdin <- in.txt
            close(fd);
            i += 2;
        }
        else
        {
            executable.push_back(cmd[i]);
            i++;
        }
    }

    // now execute the cmd left
    // we cant use execlp since it requires that we know the arguments before hand
    // so we will use execvp in this case
    char *args[executable.size() + 1];

    // iterator over args
    int it = 0;

    // &s is important here since of pointer and not copy
    for (auto &s : executable)
    {
        args[it] = (char *)s.c_str();
        it++;
    }

    args[it] = NULL;

    execvp(args[0], args);
    // some error occured
    exit(1);
}

int main()
{
    // lets store the absolute path to DB
    char start[PATH_MAX];
    getcwd(start, sizeof(start));
    dbPath = string(start) + "/DataBase.txt";

    // load the DataBase at the Start
    loadDataBase(dbPath);

    // take command parse and then execute
    while (true)
    {
        // Get the current directory to print it
        char cwd[PATH_MAX];
        if (getcwd(cwd, sizeof(cwd)) == NULL)
        {
            cout << "Error : Couldn't find CWD" << endl;
        }
        // print the cwd just like normal shell
        cout << cwd << "$ ";

        // take command as input
        string command;
        getline(cin, command);

        // check if command is exit
        if (command == "exit")
        {
            break;
        }

        // parse the command into words using tokenize in Parse.cpp
        vector<string> words = tokenize(command);

        // ********************************************
        // if words[0] == ask then we are using normal english language
        // user just pressed Enter, nothing to do
        if (words.empty())
            continue;

        if (words[0] == "ask")
        {
            // everything after "ask"  (vectors have no substr, so we build it from iterators)
            vector<string> sentence(words.begin() + 1, words.end());

            if (sentence.empty())
            {
                cout << "Type a sentence after ask" << endl;
                continue;
            }

            vector<string> guessCmd = dataBaseMatching(sentence);

            if (!guessCmd.empty())
            {
                cout << "The Command which was Matched is : " << join(guessCmd) << endl;
                cout << "Is This the Command You Wanted (Yes / No) : ";

                string resp;
                getline(cin, resp); // getline, not cin >>, so no newline is left in the buffer

                if (resp == "Yes" || resp == "yes" || resp == "y")
                {
                    words = guessCmd; // run the matched command
                }
                else
                {
                    guessCmd.clear(); // wrong guess, go to the learning part below
                }
            }

            // either nothing matched, or the user said No
            if (guessCmd.empty())
            {
                cout << "Nothing Matched." << endl;
                cout << "Type the command you actually meant : ";
                string actual;
                getline(cin, actual);
                actual = trim(actual);

                if (actual.empty())
                    continue; // nothing typed, give up

                // store:  show me the files -> ls -l
                learnCommand(join(sentence), actual);

                // and run what they typed
                words = tokenize(actual);
            }
        }

        // ********************************************

        // the break commands ( metacharacters | operators ) i will be implimenting are
        /*
            |  , > , < , >> , && , ||

            Precedence

            Level	           Operators	    What it connects
             1 (tightest)	    < > >>	      a filename to one command
             2	                  |	          commands into a pipeline
             3	                 && ||	      pipelines into a conditional list
        */

        // so now my idea is to break at only ( && , || ) and call them partition
        // then break the partitions on | and then we will only be left with simple single commands
        /*
            c1 >> f1 | c2 | c3 && c4 && c5

            p1 : c1 >> f1 | c2 | c3
            p2 : c4
            p3 : c5

            break p1
            c'1 : c1 >> f1
            c'2 : c2
            c'3 : c3

            this way we can solve it
        */

        // iterator over words
        int left = 0;
        // we will also need the exit status of the like previous command like (c1 >> f1 | c2 | c3)
        // so that we can decide according to && or || and exitstatus to execute the current part or not
        int prevExitStatus = 0;

        // we will keep going until we haven't executed the command
        while (left < words.size())
        {
            // look out for partition first
            int right = left;

            // stop when we find the end of the partition
            while (right < words.size() && words[right] != "&&" && words[right] != "||")
            {
                right++;
            }

            // check now according the previous Exit Status and the current connective that is && or || that we we should execute this or not
            if (left - 1 > 0 && words[left - 1] == "&&" && prevExitStatus != 0)
            {
                left = right + 1;
                continue;
            }
            else if (left - 1 > 0 && words[left - 1] == "||" && prevExitStatus == 0)
            {
                left = right + 1;
                continue;
            }

            // else all cases we execute

            // now we gotta break the partitions based on | and then we will get the smallest possible commands which can be executed

            // calculate all the pipes first
            int pipeCnt = 0;

            for (int k = left; k < right; k++)
            {
                if (words[k] == "|")
                {
                    pipeCnt++;
                }
            }

            // deal with pipe vs no pipe case
            if (pipeCnt == 0)
            {
                // no pipe case
                // get the smallest cmd
                vector<string> smallestCmd;

                for (int i = left; i < right; i++)
                {
                    smallestCmd.push_back(words[i]);
                }

                // deal with it if it is *cd* since we cant do cd in child
                if (smallestCmd[0] == "cd")
                {
                    // cd was typed: do it in the shell itself, no fork

                    const char *dir;
                    if (smallestCmd.size() > 1)
                    {
                        dir = smallestCmd[1].c_str(); // cd src
                    }
                    else
                    {
                        dir = getenv("HOME"); // plain "cd" goes home
                    }

                    if (dir == NULL || chdir(dir) != 0)
                    {
                        perror("cd");       // e.g. "cd: No such file or directory"
                        prevExitStatus = 1; // failed, so && and || can see it
                    }
                    else
                    {
                        prevExitStatus = 0; // worked
                    }
                }
                else
                {
                    // execute the smallest cmd which is not *cd*

                    pid_t pid = fork();

                    // check for error on fork
                    if (pid < 0)
                    {
                        // then whole pipe failed
                        perror("fork");
                        prevExitStatus = 1;
                    }
                    else if (pid == 0)
                    {
                        // inside child
                        executeSmallestCmd(smallestCmd);
                    }
                    else
                    {
                        // inside parent
                        // update the previous ExitStatus
                        int statusLast;

                        wait(&statusLast);

                        prevExitStatus = statusLast;
                    }
                }
            }
            else
            {
                // pipe case

                // create an array to store all the pipes
                int pipes[pipeCnt][2];

                for (int i = 0; i < pipeCnt; i++)
                {
                    pipe(pipes[i]);
                }

                // now lets start implimenting the smallest executable commands
                vector<string> smallestCmd;

                // we need this to check like which command we are on since
                // 3 cases
                /*
                    1) first command we only joint the write end
                    2) middle command we join both ends
                    3) end command we only join the read end
                */
                // this is a command counter
                int counter = 0;

                // status to store the status of the last command in the pipe
                int statusLast = 0;

                for (int i = left; i < right; i++)
                {
                    // store the commands until we get the pipe
                    if (words[i] != "|")
                    {
                        smallestCmd.push_back(words[i]);
                    }

                    // now execute the commands
                    if (words[i] == "|" || i == right - 1)
                    {
                        // increase the command counter
                        counter++;

                        // now execute the command
                        pid_t pid = fork();

                        // check for error on fork
                        if (pid < 0)
                        {
                            // then whole pipe failed
                            perror("fork");
                            statusLast = 1;

                            // close them specifically otherwise they will remain open forever
                            for (int j = 0; j < pipeCnt; j++) // close every pipe end in the parent
                            {
                                close(pipes[j][0]);
                                close(pipes[j][1]);
                            }

                            break;
                        }

                        if (pid == 0)
                        {
                            // we are in child
                            if (counter == 1)
                            {
                                // first pipe
                                // use dup2(old fd , new fd) makes new fd point to the old fd
                                // join only stdout
                                dup2(pipes[counter - 1][1], 1);
                            }
                            else if (counter == pipeCnt + 1)
                            {
                                // end pipe
                                // join only stdin
                                dup2(pipes[counter - 2][0], 0);
                            }
                            else
                            {
                                // middle pipes
                                // join both stdin and stdout
                                dup2(pipes[counter - 2][0], 0);
                                dup2(pipes[counter - 1][1], 1);
                            }

                            // then close EVERY pipe end (the dup2 copies on fd 0 and 1 stay open)
                            /*
                                this is important as i checked on Claude that if like u keep some write end opened
                                then The reader End like wont find EOF and problem so better to close
                            */
                            for (int j = 0; j < pipeCnt; j++)
                            {
                                close(pipes[j][0]);
                                close(pipes[j][1]);
                            }

                            // execute the command
                            executeSmallestCmd(smallestCmd);
                        }
                        else
                        {
                            // now we are in parent
                            wait(&statusLast);

                            /*
                                parent: close what this command was using, BEFORE the next fork
                                this is needed since the next guy if he reads form READ END then if someone holds the WRITE END
                                 which is this parent so it wont find EOF
                            */

                            if (counter <= pipeCnt)
                            {
                                close(pipes[counter - 1][1]); // write end of the pipe it writes into
                            }
                            if (counter > 1)
                            {
                                close(pipes[counter - 2][0]); // read end of the pipe it reads from
                            }

                            // clear the cmd
                            smallestCmd = {};
                        }
                    }
                }

                // update the previous exitStatus
                prevExitStatus = statusLast;
            }

            // update the left pointer
            left = right + 1;
        }
    }
    return 0;
}