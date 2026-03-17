#ifndef UPDOWNLOADFILE_H  
#define UPDOWNLOADFILE_H 


int remoteUrlCheck(char *remoteUrl, const char *type);
int CurlDownloadFile(char *remoteUrl, char *localPath, int timeout, int retryNum);
int CurlUploadFile(const char *remoteUrl, char *localPath);
int CurlHttpsPost(char *remoteUrl, char *postStr, char *recvBuf, int size);

#endif