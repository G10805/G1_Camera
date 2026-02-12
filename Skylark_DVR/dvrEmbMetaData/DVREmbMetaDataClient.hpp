#pragma once
#include <iostream>
#include <algorithm>
#include <string>
#include <memory>
#include <stdio.h>
#include <sys/time.h>
#include <time.h>
#include <chrono>
#include <cstring>

class DVREmbMetaDataClient {
	public:
		    DVREmbMetaDataClient();
		  
		    void put_text_onFrame_wrapper(unsigned char *cameraFeed ,unsigned char *outData,std::string dvrData);
	
};

