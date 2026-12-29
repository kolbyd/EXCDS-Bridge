// EXCDS-Bridge.cpp : Defines the initialization routines for the DLL.
//

#include "framework.h"
#include "EXCDS-Bridge.h"
#include ".\EXCDS-Bridge\CEXCDSBridge.h"
#include ".\EXCDS-Bridge\PluginSentry.h"
#include ".\EXCDS-Bridge\PluginCrashDump.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

//
//TODO: If this DLL is dynamically linked against the MFC DLLs,
//		any functions exported from this DLL which call into
//		MFC must have the AFX_MANAGE_STATE macro added at the
//		very beginning of the function.
//
//		For example:
//
//		extern "C" BOOL PASCAL EXPORT ExportedFunction()
//		{
//			AFX_MANAGE_STATE(AfxGetStaticModuleState());
//			// normal function body here
//		}
//
//		It is very important that this macro appear in each
//		function, prior to any calls into MFC.  This means that
//		it must appear as the first statement within the
//		function, even before any object variable declarations
//		as their constructors may generate calls into the MFC
//		DLL.
//
//		Please see MFC Technical Notes 33 and 58 for additional
//		details.
//

EuroScopePlugIn::CPlugIn* pMyPlugIn = nullptr;

void __declspec (dllexport) EuroScopePlugInInit(EuroScopePlugIn::CPlugIn** ppPlugInInstance)
{
	PluginSentry::Init();
	PluginCrashDump::Init();
	*ppPlugInInstance = pMyPlugIn = new CEXCDSBridge();
}

void __declspec (dllexport) EuroScopePlugInExit(void)
{
	if (pMyPlugIn) {
		static_cast<CEXCDSBridge*>(pMyPlugIn)->Shutdown();
		delete pMyPlugIn;
		pMyPlugIn = nullptr;
	}
	PluginCrashDump::Close();
	PluginSentry::Close();
}

// CEXCDSBridgeApp

BEGIN_MESSAGE_MAP(CEXCDSBridgeApp, CWinApp)
END_MESSAGE_MAP()


// CEXCDSBridgeApp construction

CEXCDSBridgeApp::CEXCDSBridgeApp()
{
	// TODO: add construction code here,
	// Place all significant initialization in InitInstance
}


// The one and only CEXCDSBridgeApp object

CEXCDSBridgeApp theApp;


// CEXCDSBridgeApp initialization

BOOL CEXCDSBridgeApp::InitInstance()
{
	CWinApp::InitInstance();

	return TRUE;
}
