/*
* Copyright (c) 2019-2025 Allwinner Technology Co., Ltd. ALL rights reserved.
*
* Allwinner is a trademark of Allwinner Technology Co.,Ltd., registered in
* the the people's Republic of China and other countries.
* All Allwinner Technology Co.,Ltd. trademarks are used with permission.
*
* DISCLAIMER
* THIRD PARTY LICENCES MAY BE REQUIRED TO IMPLEMENT THE SOLUTION/PRODUCT.
* IF YOU NEED TO INTEGRATE THIRD PARTY’S TECHNOLOGY (SONY, DTS, DOLBY, AVS OR MPEGLA, ETC.)
* IN ALLWINNERS’SDK OR PRODUCTS, YOU SHALL BE SOLELY RESPONSIBLE TO OBTAIN
* ALL APPROPRIATELY REQUIRED THIRD PARTY LICENCES.
* ALLWINNER SHALL HAVE NO WARRANTY, INDEMNITY OR OTHER OBLIGATIONS WITH RESPECT TO MATTERS
* COVERED UNDER ANY REQUIRED THIRD PARTY LICENSE.
* YOU ARE SOLELY RESPONSIBLE FOR YOUR USAGE OF THIRD PARTY’S TECHNOLOGY.
*
*
* THIS SOFTWARE IS PROVIDED BY ALLWINNER"AS IS" AND TO THE MAXIMUM EXTENT
* PERMITTED BY LAW, ALLWINNER EXPRESSLY DISCLAIMS ALL WARRANTIES OF ANY KIND,
* WHETHER EXPRESS, IMPLIED OR STATUTORY, INCLUDING WITHOUT LIMITATION REGARDING
* THE TITLE, NON-INFRINGEMENT, ACCURACY, CONDITION, COMPLETENESS, PERFORMANCE
* OR MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE.
* IN NO EVENT SHALL ALLWINNER BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
* SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT
* NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES;
* LOSS OF USE, DATA, OR PROFITS, OR BUSINESS INTERRUPTION)
* HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT,
* STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
* ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED
* OF THE POSSIBILITY OF SUCH DAMAGE.
*/
#ifndef _DBCTRL_H
#define _DBCTRL_H
#include <database/db_connector.h>
#include <sqlite3.h>
#include <string>

namespace EyeseeLinux {

#define DB_PATH "/tmp/sqlite"
#define DB_NAME "sunxi.db"
#define DB_FILE DB_PATH "/" DB_NAME

typedef enum
{
	DB_UINT32 = 1,
	DB_INT64,
	DB_UINT16,
	DB_UINT8,
	DB_TEXT,
	DB_BLOB,
	DB_FLOAT,
	DB_DOUBLE,
	DB_DATETIME
}DBC_TYPE;

struct sql_tb
{
    char item[32];
    char type[32];
};

class DBCtrl
{
public:
	DBCtrl();
	~DBCtrl();
    int init();
	void setSQL(const std::string sql);
    std::string getSQL(void) const;
    std::string getTableName(void) const;
	int insertRecord(void);
	int bufPrepare(void);
	void bufRelease(void);
	int prepare(void);
	int finish(void);
	int deleteRecord(void);
	int executeSQL(void);
	int sqlite3Exec(void);
	unsigned int getRecordCnt(void);
	int getOneLine(void *pValue[]);
	int getFilterFirstLine(void *pValue[]);
	void * getFilterFirstElement(std::string column, int idx);
	void *getElement(std::string columnName, int columnIdx, unsigned int rowNumber);
	int createTable(std::string tbName, struct sql_tb *tb, int cnt);
	void setRecord(std::string columnName, void *pValue);
	void setColumnType(DBC_TYPE *type, int *typeSize);
	void setFilter(const std::string filter);
	int deleteTable(std::string tbName);
private:
	void setTableName(const std::string name);
	void setColumnCnt(const int num);
	void createRequerySQL(void);
	void createAddSQL(void);
    std::string mName;
    std::string mSQL;
	int mColumnCnt;
	int mTmpNum;
	DBC_TYPE *mColumnType;
	int *mColumnTypeSize;
	unsigned int *mValue;
    std::string *mColumnName;
	unsigned char *mFieldKey;
	SQLCon *mSQLCon;
	DBCon *mDBCon;
	sqlite3_stmt *mSqlstmt;
    std::string mFilter;

	unsigned int	result_uint32;
	long long		result_int64;
	unsigned short	result_uint16;
	unsigned char	result_uint8;
	float			result_float;
	double			result_double;
	char (*queryBuf)[100];
};
}
#endif //DBCtrl
