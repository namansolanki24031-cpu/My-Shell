#include <bits/stdc++.h>
#include <unistd.h>
#include <limits.h>
#include <sys/wait.h>
#include <cstdio>

using namespace std;

#include "Parse.hpp"

// void print(vector<string>& words){
//     for(auto &i : words){
//         cout << i << endl;
//     }
// }

int main(){
    // take command parse and then execute
    while(true){
        // Get the current directory to print it 
        char cwd[PATH_MAX];
        if(getcwd(cwd,sizeof(cwd))==NULL){
            cout << "Error : Couldn't find CWD" << endl;
        }
        // print the cwd just like normal shell
        cout << cwd << "$ ";
        
        // take command as input
        string command;
        getline(cin,command);

        // parse the command into words using tokenize in Parse.cpp
        vector<string> words = tokenize(command);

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
        // then break the partitions on | and then we will only be left with simple singel commands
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
        
        // we will keep going until we haven't executed the command
        while(left < words.size()){
            // look out for partition first
            int right = left;
            
            // stop when we find the end of the partition
            while(right<words.size() && words[right]!="&&" && words[right]!="||"){
                right++;
            }
            
            // now we gotta break the partitions based on | and then we will get the smallest possible commands which can be executed
            int cntPipes = 0;
            // also create an array for pipe Positions which we will use later to execute smallest commands
            vector<int> pipePos;

            for(int k=left;k<right;k++){
                if(words[k]=="|"){
                    cntPipes++;
                    pipePos.push_back(k);
                }
            }

            

        }
        
    }

    // then execute it in parts 
    return 0;
}