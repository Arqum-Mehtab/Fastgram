#include "Application.h"
#include "core/Error.h"
#include <iostream>
#include <string>
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#define NOGDI
#define NOUSER
#include <windows.h>
#endif

static std::string parentDir(const std::string& path)
{
    std::size_t slash=path.find_last_of("/\\");
    if(slash==std::string::npos)
    {
        return ".";
    }
    return path.substr(0, slash);
}

static std::string joinPath(const std::string& a, const std::string& b)
{
    if(a.empty())
    {
        return b;
    }
    char last=a[a.size()-1];
    if(last=='/' || last=='\\')
    {
        return a+b;
    }
    return a+"/"+b;
}

int main(int argc, char** argv)
{
    try
    {
        std::string exePath=argc>0 ? argv[0] : ".";
#ifdef _WIN32
        char buffer[MAX_PATH]={};
        DWORD len=GetModuleFileNameA(nullptr, buffer, MAX_PATH);
        if(len>0 && len<MAX_PATH)
        {
            exePath=std::string(buffer, len);
        }
#endif
        std::string executableDirectory=parentDir(exePath);
        std::string directory=joinPath(executableDirectory, "data");
        bool smoke=false;
        bool demo=true;
        bool demoView=false;
        bool capture=false;
        for(int i=1;i<argc;i++)
        {
            std::string option=argv[i];
            if(option=="--smoke-test")
            {
                smoke=true;
            }
            else if(option=="--capture")
            {
                smoke=true;
                capture=true;
            }
            else if(option=="--demo-view")
            {
                demoView=true;
            }
            else if(option=="--empty")
            {
                demo=false;
            }
            else if(option=="--data" && i+1<argc)
            {
                i++;
                directory=argv[i];
            }
            else
            {
                throw AppError("Usage: FASTagram [--data directory] [--empty] [--smoke-test] [--demo-view] [--capture]");
            }
        }
        Application app(directory, joinPath(executableDirectory, "resources"), demo);
        return app.run(smoke, demoView, capture);
    }
    catch(const AppError& error)
    {
        std::cerr<<"FASTagram: "<<error.what()<<std::endl;
        return 1;
    }
}
