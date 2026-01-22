#include <stdint.h> //needed for special integer types
#include <time.h> //needed for srand, and timing how long the algorithm took
#include <stdio.h> //needed to print results
#include <stdbool.h> //needed for various things
#include <malloc.h> //needed for dynamic arrays
#include <stdlib.h> //needed for rand

//typedefs, for typenames i dont like typing out
typedef uint8_t u8; 
typedef uint16_t u16;
typedef uint32_t u32;
typedef unsigned int uint;

//graph struct
typedef struct {
    u16 nNodes; //number of nodes
    u16 endNode; //the node the algorithm will search paths towards
    u8** adjecencyMatrix; //a[i][j] weight of edge between nodes i and j; weight=0: no edge

    u32* distances; //array containing the length of the shortest path found from node i
    u16* pathContinue; //array containing which node we would "step on next" when going along the found path from node i

}  Graph; 

//function decalarations, see explanations down at implementations
Graph* makeGraph(u16 nNodes, u8 randAmplifier, u8 maxWeight, u16 e); 
void printGraphData(Graph* g, bool printMatrix);
void unloadGraph(Graph* g);

bool dijkstra(Graph* g);

//main
int main()
{
    srand(time(NULL)); //seed rand
    
    Graph* g = makeGraph(1000,2,200,0); if(g==NULL) return 1; //make graph, end with error if malloc failed
    //on my machine, it easily handled even 10000 nodes, so feel free to increase the parameter

    clock_t t = clock(); //track start time
    if(!dijkstra(g)) return 1; //run the algorithm, end with error if malloc failed
    t = clock() - t; //get finish time
    printf("took %f seconds\n",((double)t)/CLOCKS_PER_SEC); //log time algorithm took

    printGraphData(g,true); //print data about graph

    unloadGraph(g); //free allocated memory
    return 0; //end with no errors
}

Graph* makeGraph(u16 nNodes, u8 randAmplifier, u8 maxWeight, u16 e) //graph constructor
{
    static Graph g; //return variable
    g.nNodes = nNodes; //set node count
    g.endNode = e; //set end node

    g.adjecencyMatrix = malloc(sizeof(u8*[nNodes])); if(g.adjecencyMatrix == NULL) return NULL; //make matrix, return if malloc failed

    for(u16 i=0; i<nNodes; i++) //loop through matrix, make rows
    {
        g.adjecencyMatrix[i]=malloc(sizeof(u8[nNodes])); if(g.adjecencyMatrix[i] == NULL) return NULL; //make row, return if malloc failed
        for(u16 j=0; j<nNodes; j++) //set edge weights
        {
            g.adjecencyMatrix[i][j] = (u8)((rand() % randAmplifier == 0) && i!=j)*(rand() % maxWeight + 1);
            //1 in randAmplifier chance for an an edge to appear, which weighs between 1 and maxWeight
        }
    }
    //make graph undirected
    for(u16 i=0; i<nNodes; i++) //row loop
    {
        for(u16 j=0; j<nNodes; j++) //coloumn loop
        {
            if(g.adjecencyMatrix[i][j]!=g.adjecencyMatrix[j][i]) //if weight i->j and j->i isnt equal
            {
                if(rand() % 2 == 0) //50% chance decides which weight both is set to
                    g.adjecencyMatrix[i][j]=g.adjecencyMatrix[j][i];
                else
                    g.adjecencyMatrix[j][i]=g.adjecencyMatrix[i][j];
            }
        }
    }
    g.distances = malloc(sizeof(u32[nNodes])); if(g.distances == NULL) return NULL; //make distances array, return if malloc failed
    g.pathContinue = malloc(sizeof(u16[nNodes])); if(g.pathContinue == NULL) return NULL; //make path continue array, return if malloc failed
    for(u16 i=0; i<g.nNodes; i++) g.pathContinue[i]=UINT16_MAX; //set all elements by default to UINT16_MAX (which signals that the node is isolated, it isn't connecting anywhere)

    return &g; //return pointer
}
void printGraphData(Graph* g, bool printMatrix) //log data
{
    printf("number of nodes = %u\n",g->nNodes); //log node count
    if(printMatrix) //if node count is large, this step can take a long time, and the matrix won't be printed out in an intuitively readable way
    {
        printf("adjacency matrix:\n"); //readabilty
        for(u16 i=0; i<g->nNodes; i++) //row loop
        {
            for(u16 j=0; j<g->nNodes; j++) //coloumn loop
            {
                printf("%u\t",g->adjecencyMatrix[i][j]); //log value
            }
            printf("\n"); //new line
        }
    }
    //print path info in short form
    for(u16 i=0; i<g->nNodes; i++) //loop through nodes
    {
        printf("%u: d=%u p=%u\n",i,g->distances[i],g->pathContinue[i]); //print out path distance from each node, and the node that they follow on their path
    }
    //print paths
    for(u16 i=0; i<g->nNodes; i++) //loop through nodes
    {
        if(g->pathContinue[i]==UINT16_MAX) continue; //if node is isolated from the end node, skip
        u16 node = i; //select starting node
        do
        {
            printf("%u>",node); //print current position
            node = g->pathContinue[node]; //select next node
        }while(node!=g->endNode); //stop if end has been reached
        printf("%u\n",node); //print end
    }

}
void unloadGraph(Graph* g) //free graph form memory
{

    for(u16 i=0; i<g->nNodes; i++) //row loop
    {
        free(g->adjecencyMatrix[i]); //free row
    }
    //free allocated arrays
    free(g->adjecencyMatrix);
    free(g->pathContinue);
    free(g->distances);
}

bool dijkstra(Graph* g) //dijkstra's algorithm, based off wikipedia's description (2026/01/21)
{
//step 1: make set of unvisited nodes, which in this case is an array of bools, which track the visited status of each node
    bool* visited = malloc(sizeof(bool[g->nNodes])); if(visited==NULL) return false; //make array, return if malloc failed
//step 2: initalize distances,
    for(u16 i=0; i<g->nNodes; i++) //for each node
    {
        g->distances[i] = ( i== g->endNode ? 0 : UINT32_MAX); //UINT32_MAX signals infinty
        //set the end node's dsitance to 0, every other one to infinity
    }
    
    u16 node = g->endNode; //variable holding selected node
    bool skipToEnd = false; //variable tracking end condition
    u32 min; //variable needed for minding minimum

    for(u16 n=0; n<g->nNodes; n++) //since after each loop a new node is selected, no more than nNodes iterations will be needed
    {
//step 3: check if there are any unisolated and unvisisted nodes left, then select the one with the shortest distance from the end node
        skipToEnd=true; //skip, unless valid node is found
        min=UINT32_MAX; //initialize min to infinity
        for(u16 i=0; i<g->nNodes; i++) //look trough nodes
        {
            if(!visited[i] && g->distances[i]!=0) //unvisited and unisolated
            {
                skipToEnd = false; //if found, then skip shouldn't happen
                if(g->distances[i]<min) //if new minimum is found
                {
                    min = g->distances[i]; //update minimum variable
                    node = i; //select next node
                }

            }
        }
        if(skipToEnd) break;
//step 4: update distance of nodes neigboring the selected node, if the path through the selected node's length is shorter than the distance previously assigned 
        for(u16 i=0; i<g->nNodes; i++) //loop trough nodes
        {
            if(visited[i]==false && g->adjecencyMatrix[node][i]!=0) //if unvisited and there is an edge inbetween
            {
                if(g->distances[i] > g->adjecencyMatrix[node][i]+g->distances[node]) //if new path is shorter
                {
                    g->distances[i] = g->adjecencyMatrix[node][i]; //update distance
                    g->pathContinue[i] = node; //assign path continuation node
                }
            }
        }
//step 5: mark the selected node visited
        visited[node] = true; // -||-
    }
//step 6: end
    free(visited); //free set
    return true; //return true, because end of procedure was reached successfully
};
