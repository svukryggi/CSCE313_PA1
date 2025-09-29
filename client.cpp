/*
	Original author of the starter code
    Tanzir Ahmed
    Department of Computer Science & Engineering
    Texas A&M University
    Date: 2/8/20
	
	Please include your Name, UIN, and the date below
	Name: Dimitri Diniaco
	UIN: 333004635
	Date: 9.28.2025
*/

#include "common.h"
#include "FIFORequestChannel.h"
#include <iostream>
#include <fstream>

using namespace std;

int main (int argc, char *argv[]) {
	int opt;
	int p = -1;
	double t = -1;
	int e = -1;
	string filename = "";
	int buffercapacity = MAX_MESSAGE;
	bool new_chan = false;

	while ((opt = getopt(argc, argv, "p:t:e:f:m:c")) != -1) {
		switch (opt) {
			case 'p':
				p = atoi (optarg);
				break;
			case 't':
				t = atof (optarg);
				break;
			case 'e':
				e = atoi (optarg);
				break;
			case 'f':
				filename = optarg;
				break;
			case 'm':
				buffercapacity = atoi (optarg);
				break;
			case 'c':
				new_chan = true;
				break;
		}
	}

	/* SERVER SETUP */

	// fork & catch
	int pid = fork();
	if(pid == -1)
		return 1;
	// activating server in child process
	else if (pid == 0) {
		// converts 'm' to cstring
		char b_cstring[16];
		sprintf(b_cstring, "%d", buffercapacity);
		// args for execvp 
		char* args[] = {
			(char*)"./server", 
			(char*)"-m", 
			(char*)b_cstring, nullptr 
		};
		execvp(args[0], args);
		exit(1);
	}

    FIFORequestChannel chan("control", FIFORequestChannel::CLIENT_SIDE);

	FIFORequestChannel* default_channel = &chan;

    if (new_chan) {
        MESSAGE_TYPE nc = NEWCHANNEL_MSG;
        chan.cwrite(&nc, sizeof(MESSAGE_TYPE));

        char new_name[100];
        chan.cread(new_name, sizeof(new_name));

        default_channel = new FIFORequestChannel(new_name, FIFORequestChannel::CLIENT_SIDE);
        cout << "New channel created: " << new_name << endl;
    }

	system("mkdir -p received");
	
	// Case 1: cmd includes -p, -t, -e
	if( p != -1 && t != -1 && e != -1) {
		
		char buf[MAX_MESSAGE]; // 256
		datamsg x(p, t, e);
		
		memcpy(buf, &x, sizeof(datamsg));
		default_channel->cwrite(buf, sizeof(datamsg)); // question
		double reply;
		default_channel->cread(&reply, sizeof(double)); //answer
		cout << "For person " << p << ", at time " << t << ", the value of ecg " << e << " is " << reply << endl;
	}

	// Case 2: cmd includes -p only
	else if( p != -1 ) {

		std::ofstream myfile;
		myfile.open( "received/x1.csv" );
		double t_iter = 0;

		for( int i = 0; i < 1000; i++) {
	
			// fetch ecg 1
			datamsg x(p, t_iter, 1);
			default_channel->cwrite(&x, sizeof(datamsg));
			double reply1;
			default_channel->cread(&reply1, sizeof(double));

			// fetch ecg 2
			datamsg y(p, t_iter, 2);
			default_channel->cwrite(&y, sizeof(datamsg));
			double reply2;
			default_channel->cread(&reply2, sizeof(double));
			
			myfile << t_iter << "," << reply1 << "," << reply2 << endl;
			t_iter += 0.004;
		}

		myfile.close();
	}

	// Case 3
	else if ( filename != "") {

		filemsg fm(0, 0);
		string fname = filename;

		// Fetch file length
		int len = sizeof(filemsg) + (fname.size() + 1);
		char* buf2 = new char[len];
		memcpy(buf2, &fm, sizeof(filemsg));
		strcpy(buf2 + sizeof(filemsg), fname.c_str());
		default_channel->cwrite(buf2, len);  // I want the file length;

		__int64_t filesize = 0;
		default_channel->cread(&filesize, sizeof(__int64_t));

		char* buf3 = new char[buffercapacity];

		std::ofstream myfile;
		myfile.open( "received/" + filename, std::ios::binary );

		// loop: filesize / buff cap
		for(__int64_t i = 0; i < filesize; i += buffercapacity) {

			filemsg* file_req = (filemsg*)buf2;
			file_req->offset = i;
			file_req->length = buffercapacity;
			if(buffercapacity >  filesize - i) {
				file_req->length = filesize - i;
			}

			default_channel->cwrite(buf2, len);
			default_channel->cread(buf3, file_req->length);

			myfile.write( buf3, file_req->length );
			
		}

		delete[] buf2;
		delete[] buf3;
		myfile.close();
	}
	
	// closing the channel    
    MESSAGE_TYPE quit = QUIT_MSG;
    default_channel->cwrite(&quit, sizeof(MESSAGE_TYPE));

	if(new_chan) {
		delete default_channel;
		chan.cwrite(&quit, sizeof(MESSAGE_TYPE));
	}

}
