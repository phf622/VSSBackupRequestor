
// VSSBackupRequestorDlg.cpp : implementation file
//

#include "pch.h"
#include "framework.h"
#include "VSSBackupRequestor.h"
#include "VSSBackupRequestorDlg.h"
#include "afxdialogex.h"

#include <vss.h>
#include <vswriter.h>
#include <vsbackup.h>
#include <vsmgmt.h>
#include <shlobj.h>

#pragma comment(lib, "vssapi.lib")

// Background worker thread function declaration
UINT VssBackupWorker(LPVOID pParam);

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

// CVSSBackupRequestorDlg dialog
CVSSBackupRequestorDlg::CVSSBackupRequestorDlg(CWnd* pParent /*=nullptr*/)
	: CDialogEx(IDD_VSSBACKUPREQUESTOR_DIALOG, pParent)
{
	m_hIcon = AfxGetApp()->LoadIcon(IDR_MAINFRAME);
}

void CVSSBackupRequestorDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialogEx::DoDataExchange(pDX);

	DDX_Control(pDX, IDC_DBF_EDIT, m_editDbFolder);
	DDX_Control(pDX, IDC_DEST_EDIT, m_editDestPath);
	DDX_Control(pDX, IDSTART, m_btnStart);
	DDX_Control(pDX, IDC_STATUS, m_lblStatus);
}

BEGIN_MESSAGE_MAP(CVSSBackupRequestorDlg, CDialogEx)
	ON_WM_SYSCOMMAND()
	ON_WM_PAINT()
	ON_WM_QUERYDRAGICON()
	ON_BN_CLICKED(IDC_BTN_DBF, &CVSSBackupRequestorDlg::OnBnClickedBtnDbf)
	ON_BN_CLICKED(IDC_BTN_DEST, &CVSSBackupRequestorDlg::OnBnClickedBtnDest)
	ON_BN_CLICKED(IDSTART, &CVSSBackupRequestorDlg::OnBnClickedStart)
	ON_MESSAGE(WM_UPDATE_BACKUP_STATUS, &CVSSBackupRequestorDlg::OnUpdateBackupStatus)
END_MESSAGE_MAP()


// CVSSBackupRequestorDlg message handlers
BOOL CVSSBackupRequestorDlg::OnInitDialog()
{
	CDialogEx::OnInitDialog();

	CMenu* pSysMenu = GetSystemMenu(FALSE);
	if (pSysMenu != nullptr)
	{
		BOOL bNameValid;
		CString strAboutMenu;
		bNameValid = strAboutMenu.LoadString(IDS_ABOUTBOX);
		ASSERT(bNameValid);
		if (!strAboutMenu.IsEmpty())
		{
			pSysMenu->AppendMenu(MF_SEPARATOR);
			pSysMenu->AppendMenu(MF_STRING, IDM_ABOUTBOX, strAboutMenu);
		}
	}

	// Set the icon for this dialog.  The framework does this automatically
	//  when the application's main window is not a dialog
	SetIcon(m_hIcon, TRUE);			// Set big icon
	SetIcon(m_hIcon, FALSE);		// Set small icon

	// TODO: Add extra initialization here

	return TRUE;  // return TRUE  unless you set the focus to a control
}

// If you add a minimize button to your dialog, you will need the code below
//  to draw the icon.  For MFC applications using the document/view model,
//  this is automatically done for you by the framework.

void CVSSBackupRequestorDlg::OnPaint()
{
	if (IsIconic())
	{
		CPaintDC dc(this); // device context for painting

		SendMessage(WM_ICONERASEBKGND, reinterpret_cast<WPARAM>(dc.GetSafeHdc()), 0);

		// Center icon in client rectangle
		int cxIcon = GetSystemMetrics(SM_CXICON);
		int cyIcon = GetSystemMetrics(SM_CYICON);
		CRect rect;
		GetClientRect(&rect);
		int x = (rect.Width() - cxIcon + 1) / 2;
		int y = (rect.Height() - cyIcon + 1) / 2;

		// Draw the icon
		dc.DrawIcon(x, y, m_hIcon);
	}
	else
	{
		CDialogEx::OnPaint();
	}
}

// The system calls this function to obtain the cursor to display while the user drags
//  the minimized window.
HCURSOR CVSSBackupRequestorDlg::OnQueryDragIcon()
{
	return static_cast<HCURSOR>(m_hIcon);
}

CString ClassicBrowseFolder(HWND hWndParent, const CString& strTitle)
{
	CString strResult = _T("");
	BROWSEINFO bi = { 0 };
	bi.hwndOwner = hWndParent;
	bi.lpszTitle = strTitle;
	bi.ulFlags = BIF_RETURNONLYFSDIRS | BIF_NEWDIALOGSTYLE;

	LPITEMIDLIST pidl = ::SHBrowseForFolder(&bi);
	if (pidl != NULL)
	{
		TCHAR szPath[MAX_PATH];
		if (::SHGetPathFromIDList(pidl, szPath))
		{
			strResult = szPath;
		}
		IMalloc* pMalloc = NULL;
		if (SUCCEEDED(::SHGetMalloc(&pMalloc)))
		{
			pMalloc->Free(pidl);
			pMalloc->Release();
		}
	}
	return strResult;
}

void CVSSBackupRequestorDlg::OnBnClickedBtnDbf()
{
	CString strPath = ClassicBrowseFolder(this->GetSafeHwnd(), _T("Select the Database Folder to Backup"));
	if (!strPath.IsEmpty())
	{
		m_editDbFolder.SetWindowTextW(strPath);
	}
}

void CVSSBackupRequestorDlg::OnBnClickedBtnDest()
{
	CString strPath = ClassicBrowseFolder(this->GetSafeHwnd(), _T("Select the Backup Destination Folder"));
	if (!strPath.IsEmpty())
	{
		m_editDestPath.SetWindowTextW(strPath);
	}
}

//void CVSSBackupRequestorDlg::OnBnClickedStart()
//{
//	// --- ELEVATION CHECK ---
//	BOOL bIsElevated = FALSE;
//	HANDLE hToken = NULL;
//	if (OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY, &hToken)) {
//		TOKEN_ELEVATION elevation;
//		DWORD cbSize = sizeof(TOKEN_ELEVATION);
//		if (GetTokenInformation(hToken, TokenElevation, &elevation, sizeof(elevation), &cbSize)) {
//			bIsElevated = elevation.TokenIsElevated;
//		}
//		CloseHandle(hToken);
//	}
//
//	if (!bIsElevated)
//	{
//		AfxMessageBox(_T("Access Denied: You must run this application as an Administrator!\n\nPlease right-click the executable and choose 'Run as administrator'."), MB_ICONERROR);
//		return;
//	}
//	// -----------------------	
//
//	CString strDb, strDest;
//	m_editDbFolder.GetWindowTextW(strDb);
//	m_editDestPath.GetWindowTextW(strDest);
//
//	if (strDb.IsEmpty() || strDest.IsEmpty())
//	{
//		AfxMessageBox(_T("Please fill out all paths before starting the VSS snapshot operation."), MB_ICONEXCLAMATION);
//		return;
//	}
//
//	// --- DYNAMIC SOURCE DRIVE EXTRACTION ---
//	// Extract the first 3 characters safely (e.g. "C:\") directly out of the database string path
//	CString strSrc = _T("");
//	if (strDb.GetLength() >= 3 && strDb.GetAt(1) == _T(':'))
//	{
//		strSrc = strDb.Left(3);
//	}
//	else
//	{
//		AfxMessageBox(_T("Invalid Database Path format! Path must start with a local drive letter (e.g., C:\\)"), MB_ICONERROR);
//		return;
//	}
//
//	m_btnStart.EnableWindow(FALSE);
//	m_lblStatus.SetWindowTextW(_T("Initializing VSS Subsystem..."));
//
//	THREAD_PARAMS* pParams = new THREAD_PARAMS();
//	pParams->hWnd = this->GetSafeHwnd();
//	pParams->sourceDrive = strSrc;
//	pParams->dbFolder = strDb;
//	pParams->backupDest = strDest;
//
//	AfxBeginThread(VssBackupWorker, pParams);
//}

void CVSSBackupRequestorDlg::OnBnClickedStart()
{
	// -------------------------------------------------------------
	// 1. ALL LOCAL DECLARATIONS AT THE TOP (VC9 / C++98 Rule)
	// -------------------------------------------------------------
	BOOL bIsElevated;
	HANDLE hToken;
	TOKEN_ELEVATION elevation;
	DWORD cbSize;
	DWORD finalCopiedCount;

	CString strDb;
	CString strDest;

	bIsElevated = FALSE;
	hToken = NULL;

	// 2. RUNTIME CODE EXECUTION BEGINS HERE
	// --- ELEVATION CHECK ---
	if (OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY, &hToken)) {
		cbSize = sizeof(TOKEN_ELEVATION);
		if (GetTokenInformation(hToken, TokenElevation, &elevation, sizeof(elevation), &cbSize)) {
			bIsElevated = elevation.TokenIsElevated;
		}
		CloseHandle(hToken);
	}

	if (!bIsElevated)
	{
		AfxMessageBox(_T("Access Denied: You must run this application as an Administrator!\n\nPlease right-click the executable and choose 'Run as administrator'."), MB_ICONERROR);
		return;
	}
	// -----------------------	

	m_editDbFolder.GetWindowTextW(strDb);
	m_editDestPath.GetWindowTextW(strDest);

	if (strDb.IsEmpty() || strDest.IsEmpty())
	{
		AfxMessageBox(_T("Please fill out all paths before starting the VSS snapshot operation."), MB_ICONEXCLAMATION);
		return;
	}

	// Disable UI to prevent user double-clicking during processing
	m_btnStart.EnableWindow(FALSE);

	// Execute synchronously directly within the interface loop context
	finalCopiedCount = VSSBackup(strDb, strDest);

	// Provide a clean end-state modal alert to the operator
	if (finalCopiedCount > 0)
	{
		AfxMessageBox(_T("VSS Backup completed successfully!"), MB_ICONINFORMATION);
	}
	else
	{
		AfxMessageBox(_T("VSS Backup operation encountered an issue or found no source target files."), MB_ICONERROR);
	}

	// Restore control back to user context
	m_btnStart.EnableWindow(TRUE);
}

void SendStatusUpdate(HWND hWnd, WPARAM statusCode, const CString& message)
{
	HWND hTargetWnd = hWnd;

	// Fallback check to ensure target thread handles did not go dark
	if (!::IsWindow(hTargetWnd))
	{
		CWnd* pMain = AfxGetMainWnd();
		if (pMain) hTargetWnd = pMain->GetSafeHwnd();
	}

	if (::IsWindow(hTargetWnd))
	{
		CString* pMsgCopy = new CString(message);
		if (!::PostMessage(hTargetWnd, WM_UPDATE_BACKUP_STATUS, statusCode, (LPARAM)pMsgCopy))
		{
			delete pMsgCopy; // Prevent leak if message fails to post
		}
	}
}

LRESULT CVSSBackupRequestorDlg::OnUpdateBackupStatus(WPARAM wParam, LPARAM lParam)
{
	CString* pMsg = reinterpret_cast<CString*>(lParam);
	if (pMsg)
	{
		// Force the window text mutation
		m_lblStatus.SetWindowTextW(*pMsg);

		// Force the static text box control to physically repaint immediately
		m_lblStatus.Invalidate();
		m_lblStatus.UpdateWindow();

		// Re-enable control nodes if a terminus flag is reached
		if (wParam == STATUS_SUCCESS || wParam == STATUS_ERROR)
		{
			m_btnStart.EnableWindow(TRUE);
		}

		delete pMsg; // Safely free heap string allocated inside worker thread
	}
	return 0;
}

// Explicit structure to share UI state variables inside the copy routine
struct FILE_PROGRESS_DATA {
	HWND hDlgWnd;
	CString currentFileName;
	DWORD currentFileIndex;
	DWORD totalFilesCount;
};

// Real-time block copy event routine called natively by Windows
DWORD CALLBACK CopyProgressRoutine(
	LARGE_INTEGER TotalFileSize,
	LARGE_INTEGER TotalBytesTransferred,
	LARGE_INTEGER StreamSize,
	LARGE_INTEGER StreamBytesTransferred,
	DWORD dwStreamNumber,
	DWORD dwCallbackReason,
	HANDLE hSourceFile,
	HANDLE hDestinationFile,
	LPVOID lpData)
{
	FILE_PROGRESS_DATA* pProg = reinterpret_cast<FILE_PROGRESS_DATA*>(lpData);
	if (pProg && dwCallbackReason == CALLBACK_CHUNK_FINISHED)
	{
		// Calculate percent completion for the file currently being processed
		double percentage = 0.0;
		if (TotalFileSize.QuadPart > 0)
		{
			percentage = (double)TotalBytesTransferred.QuadPart / (double)TotalFileSize.QuadPart * 100.0;
		}

		// Format a real-time layout string
		CString progStatus;
		progStatus.Format(_T("Mirroring DB [%d/%d] : %s (%.0f%%)"),
			pProg->currentFileIndex,
			pProg->totalFilesCount,
			pProg->currentFileName,
			percentage);

		// Update the UI immediately from the block buffer thread hook
		SendStatusUpdate(pProg->hDlgWnd, STATUS_INFO, progStatus);
	}
	return PROGRESS_CONTINUE;
}

//CString GetShadowSourceDirectory(const CString& strSnapshotDeviceObject, const CString& strDbFolder)
//{
//	// -------------------------------------------------------------
//	// 1. ALL LOCAL DECLARATIONS AT THE TOP
//	// -------------------------------------------------------------
//	CString shadowVolPath;
//	CString relativeDbRoute;
//	CString finalShadowSrcDir;
//
//	shadowVolPath = strSnapshotDeviceObject;
//
//	// 2. Sanitize backslash termination on native root pathing
//	if (shadowVolPath.Right(1) != _T("\\"))
//	{
//		shadowVolPath += _T("\\");
//	}
//
//	// 3. Strip the local drive designator (e.g., "C:\") out of the source folder
//	relativeDbRoute = strDbFolder;
//	if (relativeDbRoute.GetLength() >= 3 && relativeDbRoute.GetAt(1) == _T(':'))
//	{
//		relativeDbRoute = relativeDbRoute.Mid(3);
//	}
//	relativeDbRoute.TrimLeft(_T("\\"));
//
//	// 4. Combine paths to form the complete virtualized device source string
//	finalShadowSrcDir = shadowVolPath + relativeDbRoute;
//
//	return finalShadowSrcDir;
//}
//
//DWORD CopyShadowToTarget(HWND hDlg, const CString& strShadowSrcDir, const CString& strTargetDir)
//{
//	// -------------------------------------------------------------
//	// 1. ALL LOCAL DECLARATIONS AT THE TOP
//	// -------------------------------------------------------------
//	DWORD totalFiles;
//	DWORD filesCopiedCount;
//	BOOL bWorking;
//	CString lookupString;
//	CFileFind fileFinder;
//	FILE_PROGRESS_DATA progData;
//
//	CString currentShadowFile;
//	CString currentDestFile;
//	BOOL bCancel;
//
//	totalFiles = 0;
//	filesCopiedCount = 0;
//	lookupString = strShadowSrcDir + _T("\\*.*");
//
//	// 2. Pre-calculate total files for progress reporting
//	bWorking = fileFinder.FindFile(lookupString);
//	while (bWorking)
//	{
//		bWorking = fileFinder.FindNextFile();
//		if (!fileFinder.IsDots() && !fileFinder.IsDirectory())
//		{
//			totalFiles++;
//		}
//	}
//	fileFinder.Close();
//
//	if (totalFiles == 0)
//	{
//		return 0; // No files found to copy
//	}
//
//	// 3. Initialize structural wrapper for progress updates
//	progData.hDlgWnd = hDlg;
//	progData.totalFilesCount = totalFiles;
//
//	// 4. Begin the synchronized multi-file copying pipeline
//	bWorking = fileFinder.FindFile(lookupString);
//	while (bWorking)
//	{
//		bWorking = fileFinder.FindNextFile();
//		if (!fileFinder.IsDots() && !fileFinder.IsDirectory())
//		{
//			currentShadowFile = fileFinder.GetFilePath();
//			currentDestFile = strTargetDir + _T("\\") + fileFinder.GetFileName();
//
//			// Load current iteration metadata into the structural wrapper
//			progData.currentFileName = fileFinder.GetFileName();
//			progData.currentFileIndex = filesCopiedCount + 1; // 1-based index for UI
//
//			// Fire off unmanaged Win32 copy engine with tracking callback hook
//			bCancel = FALSE;
//			if (::CopyFileExW(
//				currentShadowFile,
//				currentDestFile,
//				CopyProgressRoutine,
//				&progData,
//				&bCancel,
//				0
//			))
//			{
//				filesCopiedCount++; // Only increment if CopyFileExW returns success
//			}
//		}
//	}
//	fileFinder.Close();
//
//	return filesCopiedCount;
//}
//
//// The Background Worker Thread - Clean, Native 64-bit C++ VSS Implementation
//UINT VssBackupWorker(LPVOID pParam)
//{
//	THREAD_PARAMS* pParams = reinterpret_cast<THREAD_PARAMS*>(pParam);
//	if (!pParams) return 1;
//
//	HWND hDlg = pParams->hWnd;
//	SendStatusUpdate(hDlg, STATUS_INFO, _T("Initializing COM subsystem for VSS..."));
//
//	// 1. Initialize COM explicitly for this background thread's execution context
//	HRESULT hr = ::CoInitializeEx(NULL, COINIT_MULTITHREADED);
//	if (FAILED(hr))
//	{
//		SendStatusUpdate(hDlg, STATUS_ERROR, _T("Critical: COM initialization failed on worker thread."));
//		delete pParams;
//		return 1;
//	}
//
//	// 2. Format variables cleanly, stripping trailing paths
//	CString srcDrive = pParams->sourceDrive;
//	srcDrive.TrimRight(_T("\\ "));
//	srcDrive += _T("\\");          // Must be exactly "C:\" for VSS initialization
//
//	CString dbFolder = pParams->dbFolder;
//	dbFolder.TrimRight(_T("\\ "));
//
//	CString backupDest = pParams->backupDest;
//	backupDest.TrimRight(_T("\\ "));
//
//	// Force target destination folder to exist
//	::SHCreateDirectoryEx(hDlg, backupDest, NULL);
//
//	// VSS Object Interfaces
//	IVssBackupComponents* pBackup = NULL;
//	IVssAsync* pAsync = NULL;
//	VSS_ID snapshotSetId = GUID_NULL;
//	VSS_ID snapshotId = GUID_NULL;
//	bool bSnapshotSetStarted = false;
//
//	SendStatusUpdate(hDlg, STATUS_INFO, _T("Contacting Volume Shadow Copy Driver System..."));
//
//	// 3. Instantiate VSS Core API Engine
//	hr = ::CreateVssBackupComponents(&pBackup);
//	if (FAILED(hr))
//	{
//		SendStatusUpdate(hDlg, STATUS_ERROR, _T("Error: Cannot bind VSS subsystem components."));
//		goto ThreadCleanup;
//	}
//
//	// 4. Initialize for context routing
//	hr = pBackup->InitializeForBackup();
//	if (FAILED(hr))
//	{
//		SendStatusUpdate(hDlg, STATUS_ERROR, _T("Error: Core Backup Initialization Engine rejected setup."));
//		goto ThreadCleanup;
//	}
//
//	// 5. Explicitly declare context layer
//	hr = pBackup->SetContext(VSS_CTX_BACKUP);
//	if (FAILED(hr))
//	{
//		SendStatusUpdate(hDlg, STATUS_ERROR, _T("Error: Failed to register application backup state."));
//		goto ThreadCleanup;
//	}
//
//	// 6. Spawn the active Snapshot Set
//	hr = pBackup->StartSnapshotSet(&snapshotSetId);
//	if (FAILED(hr))
//	{
//		SendStatusUpdate(hDlg, STATUS_ERROR, _T("Error: Windows failed to provision a new snapshot session."));
//		goto ThreadCleanup;
//	}
//	bSnapshotSetStarted = true;
//
//	// 7. Add Target Disk Array to our Active Snapshot Group
//	hr = pBackup->AddToSnapshotSet((VSS_PWSZ)(LPCTSTR)srcDrive, GUID_NULL, &snapshotId);
//	if (FAILED(hr))
//	{
//		SendStatusUpdate(hDlg, STATUS_ERROR, _T("Error: Target volume disk rejected tracking. Is it a network map?"));
//		goto ThreadCleanup;
//	}
//
//	SendStatusUpdate(hDlg, STATUS_INFO, _T("Gathering Writer status and preparing transaction freezes..."));
//
//	hr = pBackup->SetBackupState(true, true, VSS_BT_FULL, false);
//	if (FAILED(hr)) {
//		SendStatusUpdate(hDlg, STATUS_ERROR, _T("Error: Failed to set backup state topology."));
//		goto ThreadCleanup;
//	}
//	// 8. Inform system writers to prepare data structures for freeze phase
//	hr = pBackup->PrepareForBackup(&pAsync);
//	if (SUCCEEDED(hr) && pAsync != NULL)
//	{
//		pAsync->Wait();
//		pAsync->Release();
//		pAsync = NULL;
//	}
//
//	SendStatusUpdate(hDlg, STATUS_INFO, _T("Executing atomic snapshot commit..."));
//
//	// 9. Execute the physical VSS Snapshot (takes 2-5 seconds)
//	hr = pBackup->DoSnapshotSet(&pAsync);
//	if (FAILED(hr))
//	{
//		SendStatusUpdate(hDlg, STATUS_ERROR, _T("Error: Physical Snapshot creation aborted by volume controller."));
//		goto ThreadCleanup;
//	}
//	pAsync->Wait();
//	pAsync->Release();
//	pAsync = NULL;
//
//	SendStatusUpdate(hDlg, STATUS_INFO, _T("Snapshot committed! Resolving safe access pathways..."));
//
//	// 10. Extract the safe kernel object path mapping
//	VSS_SNAPSHOT_PROP props;
//	hr = pBackup->GetSnapshotProperties(snapshotId, &props);
//	if (SUCCEEDED(hr))
//	{
//		// Form complete virtualized device source pathing string
//		CString finalShadowSrcDir = GetShadowSourceDirectory(props.m_pwszSnapshotDeviceObject, dbFolder);
//
//		// Safely release the properties allocation immediately after parsing
//		::VssFreeSnapshotProperties(&props);
//
//		SendStatusUpdate(hDlg, STATUS_INFO, _T("Bypassing DBMAN locks... Mirroring database files..."));
//
//		// 12. Enumerate and pre-calculate total tracking elements
//		DWORD copiesResult = CopyShadowToTarget(hDlg, finalShadowSrcDir, backupDest);
//		if (copiesResult > 0)
//		{
//			CString completedMsg;
//			completedMsg.Format(_T("Success! Saved %d database files cleanly without interrupting operations."), copiesResult);
//			SendStatusUpdate(hDlg, STATUS_SUCCESS, completedMsg);
//		}
//		else
//			SendStatusUpdate(hDlg, STATUS_ERROR, _T("Error: Database file mirroring failed or folder was empty."));
//
//	}
//	else
//	{
//		SendStatusUpdate(hDlg, STATUS_ERROR, _T("Error: Map reference resolution properties lookup failed."));
//	}
//
//ThreadCleanup:
//	// 11. Release snapshot back to the system if error loops triggered
//	if (FAILED(hr) && bSnapshotSetStarted)
//	{
//		LONG lDeletedSnapshots = 0;
//		VSS_ID nonDeletedSnapshotId = GUID_NULL;
//
//		// Fixed: Native C++ method is DeleteSnapshots, using VSS_OBJECT_SNAPSHOT_SET
//		pBackup->DeleteSnapshots(
//			snapshotSetId,
//			VSS_OBJECT_SNAPSHOT_SET,
//			TRUE,
//			&lDeletedSnapshots,
//			&nonDeletedSnapshotId
//		);
//	}
//
//	if (pBackup)
//	{
//		pBackup->Release();
//	}
//
//	::CoUninitialize();
//	delete pParams;
//	return 0;
//}

CString GetShadowSourceDirectory(const CString& strSnapshotDeviceObject, const CString& strDbFolder)
{
	// -----------------------------------
	// ALL LOCAL DECLARATIONS AT THE TOP
	// -----------------------------------
	CString shadowVolPath;
	CString relativeDbRoute;
	CString finalShadowSrcDir;

	shadowVolPath = strSnapshotDeviceObject;

	// Sanitize backslash termination on native root pathing
	if (shadowVolPath.Right(1) != _T("\\"))
	{
		shadowVolPath += _T("\\");
	}

	// Strip the local drive designator (e.g., "C:\") out of the source folder
	relativeDbRoute = strDbFolder;
	if (relativeDbRoute.GetLength() >= 3 && relativeDbRoute.GetAt(1) == _T(':'))
	{
		relativeDbRoute = relativeDbRoute.Mid(3);
	}
	relativeDbRoute.TrimLeft(_T("\\"));

	// Combine paths to form the complete virtualized device source string
	finalShadowSrcDir = shadowVolPath + relativeDbRoute;

	return finalShadowSrcDir;
}

DWORD CopyShadowToTarget(const CString& strShadowSrcDir, const CString& strTargetDir)
{
	// -------------------------------------------------------------
	// ALL LOCAL DECLARATIONS AT THE TOP (VC9 / C++98 Rule)
	// -------------------------------------------------------------
	DWORD totalFiles;
	DWORD filesCopiedCount;
	BOOL bWorking;
	CString lookupString;
	CFileFind fileFinder;
	FILE_PROGRESS_DATA progData;

	CString currentShadowFile;
	CString currentDestFile;
	BOOL bCancel;

	totalFiles = 0;
	filesCopiedCount = 0;
	lookupString = strShadowSrcDir + _T("\\*.*");

	// Pre-calculate total files for progress reporting
	bWorking = fileFinder.FindFile(lookupString);
	while (bWorking)
	{
		bWorking = fileFinder.FindNextFile();
		if (!fileFinder.IsDots() && !fileFinder.IsDirectory())
		{
			totalFiles++;
		}
	}
	fileFinder.Close();

	if (totalFiles == 0)
	{
		return 0;
	}

	// progData.hDlgWnd is removed here
	progData.totalFilesCount = totalFiles;

	bWorking = fileFinder.FindFile(lookupString);
	while (bWorking)
	{
		bWorking = fileFinder.FindNextFile();
		if (!fileFinder.IsDots() && !fileFinder.IsDirectory())
		{
			currentShadowFile = fileFinder.GetFilePath();
			currentDestFile = strTargetDir + _T("\\") + fileFinder.GetFileName();

			progData.currentFileName = fileFinder.GetFileName();
			progData.currentFileIndex = filesCopiedCount + 1;

			bCancel = FALSE;
			if (::CopyFileExW(
				currentShadowFile,
				currentDestFile,
				CopyProgressRoutine,
				&progData, // Passes struct without hWnd
				&bCancel,
				0
			))
			{
				filesCopiedCount++;
			}
		}
	}
	fileFinder.Close();

	return filesCopiedCount;
}

DWORD CVSSBackupRequestorDlg::VSSBackup(const CString& dbFolder, const CString& backupDestination)
{
	// ----------------------------------
	// ALL LOCAL DECLARATIONS AT THE TOP
	// ----------------------------------
	HRESULT hr;
	HWND hDlg;
	CString srcDrive;
	CString cleanDbFolder;
	CString backupDest;
	CString finalShadowSrcDir;
	CString completedMsg;
	DWORD copiesResult;

	IVssBackupComponents* pBackup;
	IVssAsync* pAsync;
	VSS_ID snapshotSetId;
	VSS_ID snapshotId;
	bool bSnapshotSetStarted;

	VSS_SNAPSHOT_PROP props;
	LONG lDeletedSnapshots;
	VSS_ID nonDeletedSnapshotId;

	hDlg = this->GetSafeHwnd();
	pBackup = NULL;
	pAsync = NULL;
	snapshotSetId = GUID_NULL;
	snapshotId = GUID_NULL;
	bSnapshotSetStarted = false;
	copiesResult = 0;

	// 1. Dynamic Source Drive Extraction
	if (dbFolder.GetLength() >= 3 && dbFolder.GetAt(1) == _T(':'))
	{
		srcDrive = dbFolder.Left(3);
	}
	else
	{
		AfxMessageBox(_T("Invalid format: Path must start with a drive letter (e.g., C:\\)."), MB_ICONERROR);
		return 0;
	}

	m_lblStatus.SetWindowTextW(_T("Initializing COM Subsystem..."));
	this->UpdateWindow(); // Force UI repaint immediately

	hr = ::CoInitializeEx(NULL, COINIT_MULTITHREADED);
	if (FAILED(hr))
	{
		AfxMessageBox(_T("Critical: COM initialization failed."), MB_ICONERROR);
		return 0;
	}

	cleanDbFolder = dbFolder;
	cleanDbFolder.TrimRight(_T("\\ "));

	backupDest = backupDestination;
	backupDest.TrimRight(_T("\\ "));

	::SHCreateDirectoryEx(hDlg, backupDest, NULL);

	m_lblStatus.SetWindowTextW(_T("Contacting Volume Shadow Copy Driver..."));
	this->UpdateWindow();

	hr = ::CreateVssBackupComponents(&pBackup);
	if (FAILED(hr))
	{
		AfxMessageBox(_T("Error: Cannot bind VSS subsystem components."), MB_ICONERROR);
		goto MainThreadCleanup;
	}

	hr = pBackup->InitializeForBackup();
	if (FAILED(hr))
	{
		AfxMessageBox(_T("Error: Core Backup Initialization Engine rejected setup."), MB_ICONERROR);
		goto MainThreadCleanup;
	}

	hr = pBackup->SetContext(VSS_CTX_BACKUP);
	if (FAILED(hr))
	{
		AfxMessageBox(_T("Error: Failed to register application backup state."), MB_ICONERROR);
		goto MainThreadCleanup;
	}

	hr = pBackup->StartSnapshotSet(&snapshotSetId);
	if (FAILED(hr))
	{
		AfxMessageBox(_T("Error: Windows failed to provision a new snapshot session."), MB_ICONERROR);
		goto MainThreadCleanup;
	}
	bSnapshotSetStarted = true;

	hr = pBackup->AddToSnapshotSet((VSS_PWSZ)(LPCTSTR)srcDrive, GUID_NULL, &snapshotId);
	if (FAILED(hr))
	{
		AfxMessageBox(_T("Error: Target volume disk rejected tracking. Is it a network map?"), MB_ICONERROR);
		goto MainThreadCleanup;
	}

	m_lblStatus.SetWindowTextW(_T("Gathering Writer status and preparing freezes..."));
	this->UpdateWindow();

	hr = pBackup->SetBackupState(true, true, VSS_BT_FULL, false);
	if (FAILED(hr)) {
		AfxMessageBox(_T("Error: Failed to set backup state topology."), MB_ICONERROR);
		goto MainThreadCleanup;
	}

	hr = pBackup->PrepareForBackup(&pAsync);
	if (SUCCEEDED(hr) && pAsync != NULL)
	{
		pAsync->Wait();
		pAsync->Release();
		pAsync = NULL;
	}

	m_lblStatus.SetWindowTextW(_T("Executing atomic snapshot commit..."));
	this->UpdateWindow();

	hr = pBackup->DoSnapshotSet(&pAsync);
	if (FAILED(hr))
	{
		AfxMessageBox(_T("Error: Physical Snapshot creation aborted by volume controller."), MB_ICONERROR);
		goto MainThreadCleanup;
	}
	pAsync->Wait();
	pAsync->Release();
	pAsync = NULL;

	m_lblStatus.SetWindowTextW(_T("Snapshot committed! Resolving safe access pathways..."));
	this->UpdateWindow();

	hr = pBackup->GetSnapshotProperties(snapshotId, &props);
	if (SUCCEEDED(hr))
	{
		finalShadowSrcDir = GetShadowSourceDirectory(props.m_pwszSnapshotDeviceObject, cleanDbFolder);
		::VssFreeSnapshotProperties(&props);

		m_lblStatus.SetWindowTextW(_T("Mirroring database files from shadow copy..."));
		this->UpdateWindow();

		// Run our copy routine synchronously
		copiesResult = CopyShadowToTarget(finalShadowSrcDir, backupDest);
		if (copiesResult > 0)
		{
			completedMsg.Format(_T("Success! Saved %d database files cleanly."), copiesResult);
			m_lblStatus.SetWindowTextW(completedMsg);
		}
		else
		{
			m_lblStatus.SetWindowTextW(_T("Error: Database file mirroring failed or folder was empty."));
		}
	}
	else
	{
		AfxMessageBox(_T("Error: Map reference resolution properties lookup failed."), MB_ICONERROR);
	}

MainThreadCleanup:
	if (FAILED(hr) && bSnapshotSetStarted)
	{
		lDeletedSnapshots = 0;
		nonDeletedSnapshotId = GUID_NULL;

		pBackup->DeleteSnapshots(
			snapshotSetId,
			VSS_OBJECT_SNAPSHOT_SET,
			TRUE,
			&lDeletedSnapshots,
			&nonDeletedSnapshotId
		);
	}

	if (pBackup)
	{
		pBackup->Release();
	}

	::CoUninitialize();
	return copiesResult;
}