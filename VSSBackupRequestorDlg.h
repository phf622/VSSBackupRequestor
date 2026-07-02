
// VSSBackupRequestorDlg.h : header file
//

#pragma once
#include <afxwin.h>
#include <afxcmn.h>
#include <afxdlgs.h> 

#define WM_UPDATE_BACKUP_STATUS (WM_USER + 100)

#define STATUS_INFO    0
#define STATUS_ERROR   1
#define STATUS_SUCCESS 2

struct THREAD_PARAMS {
	HWND hWnd;
	CString sourceDrive;
	CString dbFolder;
	CString backupDest;
};


// CVSSBackupRequestorDlg dialog
class CVSSBackupRequestorDlg : public CDialogEx
{
// Construction
public:
	CVSSBackupRequestorDlg(CWnd* pParent = nullptr);	// standard constructor

// Dialog Data
#ifdef AFX_DESIGN_TIME
	enum { IDD = IDD_VSSBACKUPREQUESTOR_DIALOG };
#endif

	protected:
	virtual void DoDataExchange(CDataExchange* pDX);	// DDX/DDV support


// Implementation
protected:
	HICON m_hIcon;

	// Generated message map functions
	virtual BOOL OnInitDialog();
	afx_msg void OnPaint();
	afx_msg HCURSOR OnQueryDragIcon();

	CEdit m_editDbFolder;
	CEdit m_editDestPath;
	CButton m_btnStart;
	CStatic m_lblStatus;

	DECLARE_MESSAGE_MAP()
	afx_msg LRESULT OnUpdateBackupStatus(WPARAM wParam, LPARAM lParam);
public:
	afx_msg void OnBnClickedBtnDbf();
	afx_msg void OnBnClickedBtnDest();
	afx_msg void OnBnClickedStart();

	DWORD VSSBackup(const CString& dbFolder, const CString& backupDestination);
};
