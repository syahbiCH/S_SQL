# - Indonesia

## 📖 S_SQL

`S_SQL` adalah sebuah library berbasis Pawn yang dirancang untuk membantu developer **SA:MP** dalam membangun dan menjalankan query **SQL** dengan lebih mudah, terstruktur, dan juga efisien.

Library ini menyediakan beberapa fungsi untuk mengelola query **SQL** tanpa harus selalu menuliskan query **SQL** secara manual.

`S_SQL` dibuat untuk developer yang ingin memiliki struktur database code yang lebih rapi tanpa harus mengorbankan fleksibilitas SQL.

## 📦 Catatan sebelum menggunakan

Sebelum menggunakan `S_SQL`, pastikan anda sudah memiliki:

| Dependency |
|---|
| SA:MP/OpenMP Server |
| Pawn Compiler |
| MySQL Plugins |
| PawnPlus |
| YSI-Includes |

**Dependencies:**

- [SA-MP Standard Library](https://github.com/pawn-lang/samp-stdlib)
- [Pawn Standard Library](https://github.com/pawn-lang/pawn-stdlib)
- [SA-MP MySQL Plugin](https://github.com/pBlueG/SA-MP-MySQL)
- [PawnPlus](https://github.com/IllidanS4/PawnPlus)
- [YSI-Includes](https://github.com/pawn-lang/YSI-Includes)

## 🛠️ Contoh penggunaan

Berikut adalah contoh penggunaan `S_SQL`.

### 1. Mengambil data (SQL_Select)

```c
CMD:getaccount(playerid,params[])
{
    new name[MAX_PLAYER_NAME];
    GetPlayerName(playerid,name,sizeof name);
    SQL_Select("account","name","character_name",name,.limit=1);
    new row = cache_num_rows();
    if(row < 1) SendClientMessage(playerid,0xFFFFFFFF,"ERROR: Unable to find your account");
    new account[MAX_PLAYER_NAME];
    cache_get_value_index(0,0,account,sizeof account);
    new string[144];
    format(string,sizeof string,"ACCOUNT: Your account name is: %s",account);
    SendClientMessage(playerid,0xFFFFFFFF,string);
    return 1;
}
```

### 2. Memperbarui data (SQL_Update)

```c
CMD:setaccountname(playerid,params[])
{
    new oldAccount[MAX_PLAYER_NAME],newAccount[MAX_PLAYER_NAME];
    if(sscanf(params,"s[24]s[24]",oldAccount,newAccount)) return SendClientMessage(playerid,0xFFFFFFFF,"USAGE: /setaccountname [Old Name] [New Name]");
    SQL_Update("account","name",newAccount,"name",oldAccount,.limit=1);
    new row = cache_affected_rows();
    if(row < 1) return SendClientMessage(playerid,0xFFFFFFFF,"ERROR: Unable to change the account name");
    new string[144];
    format(string,sizeof string,"ACCOUNT: Successfully changing account with name '%s' to '%s'",oldAccount,newAccount);
    SendClientMessage(playerid,0xFFFFFFFF,string);
    return 1;
}
```
---
## ⚙️ Cara memasang

Ada dua cara untuk memasang `S_SQL`.

### 1. Instalasi manual

**Step 1.** Download repository, bisa dengan menggunakan command di bawah ini.

```bash
git clone https://github.com/syahbiCH/S_SQL.git
```

**Step 2.** Buka folder tempat anda mendownload file tersebut, salin file:

```text
S_SQL.inc
```

**Step 3.** Pindahkan file tersebut ke folder library server anda.

- SA:MP

```text
pawno/
├── include/
│   ├── a_samp.inc
│   ├── a_mysql.inc
│   ├── PawnPlus.inc
└── └── S_SQL.inc
```

- OpenMP

```text
pawno/
├── include/
│   ├── a_samp.inc
│   ├── a_mysql.inc
│   ├── PawnPlus.inc
└── └── S_SQL.inc
```

### 2. Menggunakan sampctl

Jalankan command di bawah ini untuk memasang library dengan **sampctl**.

```bash
sampctl package install syahbiCH/S_SQL
```

## 🔧 Konfigurasi

Sebelum menggunakan `S_SQL`, pastikan anda melakukan hal ini.

### 1. Mendefinisikan SQL connection(Optional)

Jika anda memanggil library `S_SQL` sebelum variable koneksi handler, maka hal ini wajib dilakukan. Deklarasikan terlebih dahulu **SQL_CONNECTION** dengan variable handler anda, contoh: 

```c
new MySQL:g_SQL;
#define SQL_CONNECTION g_SQL
```

Baru setelah itu anda bisa memanggil library `S_SQL`

```c
#include <S_SQL>
```

### 2. Pastikan urutan Library benar.

Disarankan urutan Library seperti yang ada di bawah ini.
```c
#include <a_samp>
#include <PawnPlus>
#include <a_mysql>
new MySQL:g_SQL;
#define SQL_CONNECTION g_SQL
#include <S_SQL>
```

**Penting:**

- `PawnPlus` wajib di-include sebelum S_SQL.
- `a_mysql` wajib di-include sebelum S_SQL.
- Variabel koneksi yang digunakan pada `SQL_CONNECTION` harus sudah dideklarasikan sebelum `S_SQL` di-include.
- `S_SQL` sebaiknya di-include sebelum `YSI`.

Jika anda menggunakan YSI sebelum S_SQL, definisikan terlebih dahulu `YSI_NO_HEAP_MALLOC`. Contoh: 

```c
#define YSI_NO_HEAP_MALLOC
#include <a_samp>
#include <PawnPlus>
#include <a_mysql>
new MySQL:g_SQL;
#define SQL_CONNECTION g_SQL
#include <S_SQL>
```

### 3. Menghubungkan Database

Setelah konfigurasi selesai, hubungkan server ke database menggunakan fungsi dari SA-MP MySQL Plugin.

Contoh:

```c
public OnGameModeInit()
{
    g_SQL = mysql_connect("HOSTNAME","USERNAME","PASSWORD","DATABASE");
    return 1;
}
```

Pastikan koneksi database berhasil sebelum menjalankan fungsi `S_SQL`.

---

## 🚀 Fungsi bawaan pada Query Formatting System

`S_SQL` menyediakan beberapa bawaan utama untuk menjalankan query database, yaitu: 
|No|Function|
|---|---|
|1|SQL_Insert|
|2|SQL_Update|
|3|SQL_Select|
|4|SQL_Delete|

### 1. SQL_Insert

Digunakan untuk memasukkan data baru ke dalam tabel.

**Syntax:**

```c
SQL_Insert(const table[],const datas[],const values[]);
```

**Contoh penggunaan:**

```c
SQL_Insert("players","name,money,level","David,5000,1");
```

Query:

```sql
INSERT INTO `players`(`name`,`money`,`level`) VALUES ('David','5000','1');
```

### 2. SQL_Update

Digunakan untuk memperbarui data yang sudah tersedia di dalam tabel database.

**Syntax:**

```c
SQL_Update(const table[],const data_update[],const data_values[],const condition[] = "",const condition_value[] = "",E_SQL_CONDITION:condition_type = S_SQL_CONDITION_AND,limit = S_SQL_UNDEFINED_INT,const condition_operator[] = "=");
```

**Contoh sederhana:**

```c
SQL_Update("players","money,level","10000,5","id","1");
```

Query yang dihasilkan:

```sql
UPDATE `players` SET `players`.`money`='10000',`players`.`level`='5' WHERE `players`.`id`='1';
```

**Menggunakan beberapa kondisi:**

```c
SQL_Update("players","money","10000","id,level","1,5");
```

Query yang dihasilkan: 

```sql
UPDATE `players` SET `players`.`money`='10000' WHERE `players`.`id`='1' AND `players`.`level`='5';
```

**Menggunakan OR:**

```c
SQL_Update("players","money","10000","id,level","1,5",S_SQL_CONDITION_OR);
```

Query yang dihasilkan: 

```sql
UPDATE `players` SET `players`.`money`='10000' WHERE `players`.`id`='1' OR `players`.`level`='5';
```

**Menggunakan operator khusus:**

S_SQL mendukung beberapa operator berikut:

| Operator | Fungsi |
|---|---|
| `=` | Sama dengan |
| `!=` | Tidak sama dengan |
| `<>` | Tidak sama dengan |
| `>` | Lebih besar |
| `<` | Lebih kecil |
| `>=` | Lebih besar atau sama dengan |
| `<=` | Lebih kecil atau sama dengan |
| `LIKE` | Pencarian berdasarkan pola |

Contoh:

```c
SQL_Update("players","money","10000","level","5",S_SQL_CONDITION_AND,.condition_operator=">=");
```

Query yang dihasilkan: 

```sql
UPDATE `players` SET `players`.`money` = '10000' WHERE `players`.`id` = '1' OR `players`.`level` = '5';
```

### 3. SQL_Select

Digunakan untuk menjalankan query pengambilan data.

**Syntax:**

```c
SQL_Select(const table[],const data[],const condition[] = "",const condition_value[] = "",E_SQL_CONDITION:condition_type = S_SQL_CONDITION_AND,limit = S_SQL_UNDEFINED_INT,offset = S_SQL_UNDEFINED_INT,const condition_operator[] = "=");
```

**Contoh sederhana:**

```c
SQL_Select("players","id,name,money");
```

Query yang dihasilkan:

```sql
SELECT `id`,`name`,`money` FROM `players`;
```

**Menggunakan kondisi:**

```c
SQL_Select("players","id,name,money","id","1");
```

Query:

```sql
SELECT `id`,`name`,`money` FROM `players` WHERE `players`.`id`='1';
```

**Menggunakan LIMIT:**

```c
SQL_Select("players","*",.limit=10);
```

Query:

```sql
SELECT * FROM `players` LIMIT 10;
```

**Menggunakan OFFSET:**

```c
SQL_Select("players","*",.limit=10,.offset=20);
```

Query:

```sql
SELECT * FROM `players` LIMIT 10 OFFSET 20;
```

---

## 🧩 Query Formatting System

Selain dapat menggunakan fungsi bawaan, anda juga dapat membuat fungsi query anda sendiri menggunakan template dan memasukkan data secara dinamis.

### 1. S_SQL_RegisterFormatString

Digunakan untuk mendaftarkan sebuah string dengan nama alias tertentu.

```c
S_SQL_RegisterFormatString(const value[],const saveAs[]);
```

Contoh:

```c
S_SQL_RegisterFormatString("players", "table");
S_SQL_RegisterFormatString("David", "player_name");
```

### 2. S_SQL_RegisterFormatInt

Sama seperti `S_SQL_RegisterFormatString`, bedanya ini untuk integer.

```c
S_SQL_RegisterFormatInt(
    value,
    const saveAs[]
);
```

Contoh:

```c
S_SQL_RegisterFormatInt(100, "player_id");
S_SQL_RegisterFormatInt(5000, "money");
```

### 3. S_SQL_FormatQuery

Digunakan untuk membangun query berdasarkan template yang sudah disiapkan. Contoh: 

```c
stock SQL_FindName(const table[],const name[])
{
    S_SQL_RegisterFormatString(table, "table");
    S_SQL_RegisterFormatString(name, "name");
    new query[SQL_QUERY_SIZE];
    format(query,sizeof query,"%s",S_SQL_FormatQuery("SELECT * FROM [Table:<table>] WHERE name = [EnterString:<name>]"));
    print(query);
    return 1;
}

public OnGamemodeInit()
{
    SQL_FindName("players","David");
    return 1;
}
```
Hasil:
```sql
SELECT * FROM `players` WHERE name = 'David'
```

### 4. S_SQL_FormatQueryTo

Sama seperti `S_SQL_FormatQuery`, naun jika `S_SQL_FormatQuery` langsung mengembalikan hasil Querynya, `S_SQL_FormatQueryTo` menyimpan hasil Query pada variable.

```c
stock SQL_SelectTable(const table[])
{
    S_SQL_RegisterFormatString(table, "table");
    new query[SQL_QUERY_SIZE];
    S_SQL_FormatQueryTo(query,sizeof query,"SELECT * FROM [Table:<table>]");
    print(query);
    return 1;
}

public OnGamemodeInit()
{
    SQL_SelectTable("players");
    return 1;
}
```
Hasil: 
```sql
SELECT * FROM `players`
```

Fungsi ini mengembalikan `true` jika berhasil dan `false` jika terjadi kesalahan.

### 5. Format Directives

Berikut merupakan directive yang tersedia dalam sistem formatting `S_SQL`.

| Directive | Kegunaan |
|---|---|
| `[Table:<alias>]` | Memasukkan nama tabel yang sudah terdaftar |
| `[EnterInt:<alias>]` | Memasukkan langsung nilai integer |
| `[EnterString:<alias>]` | Memasukkan langsung string dengan escaping |
| `[EnterUnsigned:<alias>]` | Memasukkan angka non-negatif |
| `[DataUpdateFormat:<columns,values>]` | Membentuk pasangan kolom dan value untuk UPDATE |
| `[ConditionFormat:<columns,values,type,operator>]` | Membentuk kondisi WHERE |
| `[ColumnListFormat:<alias>]` | Membentuk daftar kolom |
| `[InsertFormat:<columns,values>]` | Membentuk daftar kolom dan VALUES untuk INSERT |
| `[IfStringHasValue:<var1,var2,...>]{CODE}` | CODE berjalan jika var1, var2, dan seterusnya memiliki nilai string(Tidak kosong) |
| `[IfIntHasValue:<var1,var2,...>]{}` | CODE berjalan jika var1, var2, dan seterusnya memiliki nilai(Tidak kosong) |

**Contoh penggunaan conditional directive:**

```c
S_SQL_RegisterFormatString("players", "table");
S_SQL_RegisterFormatString("name", "column");
S_SQL_RegisterFormatString("David", "name");
new query[SQL_QUERY_SIZE];
S_SQL_FormatQueryTo(query,sizeof query,"SELECT * FROM [Table:<table>] [IfStringHasValue:<name>]{WHERE [EnterString:<column>] = '[EnterString:<name>]'}");
```
Hasil: 
```sql
SELECT * FROM `players` WHERE `name` = 'David'
```

Conditional directive memungkinkan bagian query ditambahkan hanya ketika data yang dibutuhkan tersedia.

### 6. Conditional Formatting

S_SQL juga menyediakan conditional formatting untuk menyusun query yang lebih dinamis.

Contohnya:

```c
S_SQL_RegisterFormatString("players","table");
S_SQL_RegisterFormatString("id","condition");
S_SQL_RegisterFormatString("1","condition_value");
new query[SQL_QUERY_SIZE];
S_SQL_FormatQueryTo(query,sizeof query,"SELECT * FROM [Table:<table>] [IfStringHasValue:<condition,condition_value>]{WHERE [ConditionFormat:<condition,condition_value>]}");
```
Hasil: 
```sql
SELECT * FROM `players` WHERE `players`.`id`='1'
```

## 🧩 Query Chain Format

### Cara penggunaan
Prefix: `S_SQL`

Contoh 1:
```c
S_SQL.Table("account").Select("*").Where("id",SQL_EQUAL,"1").Limit(5);
```
Hasil: 
```sql
SELECT * FROM `account` WHERE `account`.`id`='1' LIMIT 5
```

Contoh 2:
```c
S_SQL.Table("account").Update("name","David").Update("level","1").Where("id",SQL_EQUAL,"1").OrWhere("staff",SQL_EQUAL,"1").Limit(1);
```
Hasil: 
```sql
UPDATE `account` SET `account`.`name`='David',`account`.`level`='1' WHERE `account`.`id`='1' OR `account`.`staff`='1' LIMIT 1
```

Anda bisa menggunakannya tanpa susunan yang berurutan

Contoh:
```c
S_SQL.Limit(5).Where("id",SQL_EQUAL,"1").Select("*").Table("account");
```
Hasil: 
```sql
SELECT * FROM `account` WHERE `account`.`id`='1' LIMIT 5
```

---

## ⚠️ Important Notes

- Pastikan koneksi MySQL sudah tersedia sebelum menjalankan query.
- Pastikan seluruh dependencies sudah terpasang.
- Jangan menggunakan S_SQL sebelum meng-include PawnPlus dan a_mysql.
- Perhatikan kapasitas buffer ketika membuat query yang panjang.
- Gunakan `WHERE` pada UPDATE jika hanya ingin mengubah data tertentu.
- `SQL_Select` tidak menyediakan row fetching secara langsung.
- Fungsi query bawaan menunggu hasil eksekusi melalui mekanisme Task dari PawnPlus.

---

## 📄 License

S_SQL is licensed under the MIT License.

See [LICENSE](LICENSE) for more information.

## 🤝 Contributing

Laporan bug, dan saran sangat diterima!

Jika Anda menemukan masalah atau memiliki gagasan untuk menyempurnakan `S_SQL`, silakan buka **issue** atau kirimkan **pull request**.

## 👨‍💻 Author

**syahbiCH**

GitHub: [@syahbiCH](https://github.com/syahbiCH)

Repository: [S_SQL](https://github.com/syahbiCH/S_SQL)

# - English

## 📖 S_SQL

`S_SQL` is a Pawn-based library designed to help **SA:MP** developers build and execute **SQL** queries more easily, in a more structured way, and more efficiently.

This library provides several functions to manage **SQL** queries without always having to write **SQL** queries manually.

`S_SQL` is built for developers who want a cleaner database code structure without sacrificing SQL flexibility.

## 📦 Notes before using

Before using `S_SQL`, make sure you already have:

| Dependency |
|---|
| SA:MP/OpenMP Server |
| Pawn Compiler |
| MySQL Plugins |
| PawnPlus |
| YSI-Includes |

**Dependencies:**

- [SA-MP Standard Library](https://github.com/pawn-lang/samp-stdlib)
- [Pawn Standard Library](https://github.com/pawn-lang/pawn-stdlib)
- [SA-MP MySQL Plugin](https://github.com/pBlueG/SA-MP-MySQL)
- [PawnPlus](https://github.com/IllidanS4/PawnPlus)
- [YSI-Includes](https://github.com/pawn-lang/YSI-Includes)

## 🛠️ Usage examples

Here are usage examples for `S_SQL`.

### 1. Fetching data (SQL_Select)

```c
CMD:getaccount(playerid,params[])
{
    new name[MAX_PLAYER_NAME];
    GetPlayerName(playerid,name,sizeof name);
    SQL_Select("account","name","character_name",name,.limit=1);
    new row = cache_num_rows();
    if(row < 1) SendClientMessage(playerid,0xFFFFFFFF,"ERROR: Unable to find your account");
    new account[MAX_PLAYER_NAME];
    cache_get_value_index(0,0,account,sizeof account);
    new string[144];
    format(string,sizeof string,"ACCOUNT: Your account name is: %s",account);
    SendClientMessage(playerid,0xFFFFFFFF,string);
    return 1;
}
```

### 2. Updating data (SQL_Update)

```c
CMD:setaccountname(playerid,params[])
{
    new oldAccount[MAX_PLAYER_NAME],newAccount[MAX_PLAYER_NAME];
    if(sscanf(params,"s[24]s[24]",oldAccount,newAccount)) return SendClientMessage(playerid,0xFFFFFFFF,"USAGE: /setaccountname [Old Name] [New Name]");
    SQL_Update("account","name",newAccount,"name",oldAccount,.limit=1);
    new row = cache_affected_rows();
    if(row < 1) return SendClientMessage(playerid,0xFFFFFFFF,"ERROR: Unable to change the account name");
    new string[144];
    format(string,sizeof string,"ACCOUNT: Successfully changing account with name '%s' to '%s'",oldAccount,newAccount);
    SendClientMessage(playerid,0xFFFFFFFF,string);
    return 1;
}
```
---
## ⚙️ How to install

There are two ways to install `S_SQL`.

### 1. Manual installation

**Step 1.** Download the repository, which you can do using the command below.

```bash
git clone https://github.com/syahbiCH/S_SQL.git
```

**Step 2.** Open the folder where you downloaded the file, and copy the file:

```text
S_SQL.inc
```

**Step 3.** Move the file to your server's library folder.

- SA:MP

```text
pawno/
├── include/
│   ├── a_samp.inc
│   ├── a_mysql.inc
│   ├── PawnPlus.inc
└── └── S_SQL.inc
```

- OpenMP

```text
pawno/
├── include/
│   ├── a_samp.inc
│   ├── a_mysql.inc
│   ├── PawnPlus.inc
└── └── S_SQL.inc
```

### 2. Using sampctl

Run the command below to install the library with **sampctl**.

```bash
sampctl package install syahbiCH/S_SQL
```

## 🔧 Configuration

Before using `S_SQL`, make sure you do this.

### 1. Defining the SQL connection (Optional)

If you call the `S_SQL` library before the connection handler variable, this is mandatory. First declare **SQL_CONNECTION** with your handler variable, for example:

```c
new MySQL:g_SQL;
#define SQL_CONNECTION g_SQL
```

Only after that can you call the `S_SQL` library

```c
#include <S_SQL>
```

### 2. Make sure the library order is correct.

The recommended library order is as shown below.
```c
#include <a_samp>
#include <PawnPlus>
#include <a_mysql>
new MySQL:g_SQL;
#define SQL_CONNECTION g_SQL
#include <S_SQL>
```

**Important:**

- `PawnPlus` must be included before S_SQL.
- `a_mysql` must be included before S_SQL.
- The connection variable used in `SQL_CONNECTION` must already be declared before `S_SQL` is included.
- `S_SQL` should be included before `YSI`.

If you use YSI before S_SQL, define `YSI_NO_HEAP_MALLOC` first. Example:

```c
#define YSI_NO_HEAP_MALLOC
#include <a_samp>
#include <PawnPlus>
#include <a_mysql>
new MySQL:g_SQL;
#define SQL_CONNECTION g_SQL
#include <S_SQL>
```

### 3. Connecting the Database

After configuration is complete, connect the server to the database using functions from the SA-MP MySQL Plugin.

Example:

```c
public OnGameModeInit()
{
    g_SQL = mysql_connect("HOSTNAME","USERNAME","PASSWORD","DATABASE");
    return 1;
}
```

Make sure the database connection succeeds before running `S_SQL` functions.

---

## 🚀 Built-in functions on Query Formatting System

`S_SQL` provides several main built-in functions to run database queries, namely:
|No|Function|
|---|---|
|1|SQL_Insert|
|2|SQL_Update|
|3|SQL_Select|

### 1. SQL_Insert

Used to insert new data into a table.

**Syntax:**

```c
SQL_Insert(const table[],const datas[],const values[]);
```

**Usage example:**

```c
SQL_Insert("players","name,money,level","David,5000,1");
```

Query:

```sql
INSERT INTO `players`(`name`,`money`,`level`) VALUES ('David','5000','1');
```

### 2. SQL_Update

Used to update existing data in a database table.

**Syntax:**

```c
SQL_Update(const table[],const data_update[],const data_values[],const condition[] = "",const condition_value[] = "",E_SQL_CONDITION:condition_type = S_SQL_CONDITION_AND,limit = S_SQL_UNDEFINED_INT,const condition_operator[] = "=");
```

**Simple example:**

```c
SQL_Update("players","money,level","10000,5","id","1");
```

Generated query:

```sql
UPDATE `players` SET `players`.`money`='10000',`players`.`level`='5' WHERE `players`.`id`='1';
```

**Using multiple conditions:**

```c
SQL_Update("players","money","10000","id,level","1,5");
```

Generated query:

```sql
UPDATE `players` SET `players`.`money`='10000' WHERE `players`.`id`='1' AND `players`.`level`='5';
```

**Using OR:**

```c
SQL_Update("players","money","10000","id,level","1,5",S_SQL_CONDITION_OR);
```

Generated query:

```sql
UPDATE `players` SET `players`.`money`='10000' WHERE `players`.`id`='1' OR `players`.`level`='5';
```

**Using custom operators:**

S_SQL supports the following operators:

| Operator | Function |
|---|---|
| `=` | Equal to |
| `!=` | Not equal to |
| `<>` | Not equal to |
| `>` | Greater than |
| `<` | Less than |
| `>=` | Greater than or equal to |
| `<=` | Less than or equal to |
| `LIKE` | Pattern-based search |

Example:

```c
SQL_Update("players","money","10000","level","5",S_SQL_CONDITION_AND,.condition_operator=">=");
```

Generated query:

```sql
UPDATE `players` SET `players`.`money` = '10000' WHERE `players`.`id` = '1' OR `players`.`level` = '5';
```

### 3. SQL_Select

Used to run data retrieval queries.

**Syntax:**

```c
SQL_Select(const table[],const data[],const condition[] = "",const condition_value[] = "",E_SQL_CONDITION:condition_type = S_SQL_CONDITION_AND,limit = S_SQL_UNDEFINED_INT,offset = S_SQL_UNDEFINED_INT,const condition_operator[] = "=");
```

**Simple example:**

```c
SQL_Select("players","id,name,money");
```

Generated query:

```sql
SELECT `id`,`name`,`money` FROM `players`;
```

**Using conditions:**

```c
SQL_Select("players","id,name,money","id","1");
```

Query:

```sql
SELECT `id`,`name`,`money` FROM `players` WHERE `players`.`id`='1';
```

**Using LIMIT:**

```c
SQL_Select("players","*",.limit=10);
```

Query:

```sql
SELECT * FROM `players` LIMIT 10;
```

**Using OFFSET:**

```c
SQL_Select("players","*",.limit=10,.offset=20);
```

Query:

```sql
SELECT * FROM `players` LIMIT 10 OFFSET 20;
```

---

## 🧩 Query Formatting System

In addition to using built-in functions, you can also create your own query functions using templates and insert data dynamically.

### 1. S_SQL_RegisterFormatString

Used to register a string with a specific alias name.

```c
S_SQL_RegisterFormatString(const value[],const saveAs[]);
```

Example:

```c
S_SQL_RegisterFormatString("players", "table");
S_SQL_RegisterFormatString("David", "player_name");
```

### 2. S_SQL_RegisterFormatInt

Same as `S_SQL_RegisterFormatString`, except this one is for integers.

```c
S_SQL_RegisterFormatInt(
    value,
    const saveAs[]
);
```

Example:

```c
S_SQL_RegisterFormatInt(100, "player_id");
S_SQL_RegisterFormatInt(5000, "money");
```

### 3. S_SQL_FormatQuery

Used to build a query based on a prepared template. Example:

```c
stock SQL_FindName(const table[],const name[])
{
    S_SQL_RegisterFormatString(table, "table");
    S_SQL_RegisterFormatString(name, "name");
    new query[SQL_QUERY_SIZE];
    format(query,sizeof query,"%s",S_SQL_FormatQuery("SELECT * FROM [Table:<table>] WHERE name = [EnterString:<name>]"));
    print(query);
    return 1;
}

public OnGamemodeInit()
{
    SQL_FindName("players","David");
    return 1;
}
```
Result:
```sql
SELECT * FROM `players` WHERE name = 'David'
```

### 4. S_SQL_FormatQueryTo

Same as `S_SQL_FormatQuery`, except that if `S_SQL_FormatQuery` returns the query result directly, `S_SQL_FormatQueryTo` stores the query result in a variable.

```c
stock SQL_SelectTable(const table[])
{
    S_SQL_RegisterFormatString(table, "table");
    new query[SQL_QUERY_SIZE];
    S_SQL_FormatQueryTo(query,sizeof query,"SELECT * FROM [Table:<table>]");
    print(query);
    return 1;
}

public OnGamemodeInit()
{
    SQL_SelectTable("players");
    return 1;
}
```
Result:
```sql
SELECT * FROM `players`
```

This function returns `true` on success and `false` if an error occurs.

### 5. Format Directives

Here are the directives available in the `S_SQL` formatting system.

| Directive | Purpose |
|---|---|
| `[Table:<alias>]` | Inserts a registered table name |
| `[EnterInt:<alias>]` | Directly inserts an integer value |
| `[EnterString:<alias>]` | Directly inserts a string with escaping |
| `[EnterUnsigned:<alias>]` | Inserts a non-negative number |
| `[DataUpdateFormat:<columns,values>]` | Builds column and value pairs for UPDATE |
| `[ConditionFormat:<columns,values,type,operator>]` | Builds a WHERE condition |
| `[ColumnListFormat:<alias>]` | Builds a list of columns |
| `[InsertFormat:<columns,values>]` | Builds a column list and VALUES for INSERT |
| `[IfStringHasValue:<var1,var2,...>]{CODE}` | CODE runs if var1, var2, and so on have a string value (not empty) |
| `[IfIntHasValue:<var1,var2,...>]{}` | CODE runs if var1, var2, and so on have a value (not empty) |

**Conditional directive usage example:**

```c
S_SQL_RegisterFormatString("players", "table");
S_SQL_RegisterFormatString("name", "column");
S_SQL_RegisterFormatString("David", "name");
new query[SQL_QUERY_SIZE];
S_SQL_FormatQueryTo(query,sizeof query,"SELECT * FROM [Table:<table>] [IfStringHasValue:<name>]{WHERE [EnterString:<column>] = '[EnterString:<name>]'}");
```
Result:
```sql
SELECT * FROM `players` WHERE `name` = 'David'
```

Conditional directives allow parts of a query to be added only when the required data is available.

### 6. Conditional Formatting

S_SQL also provides conditional formatting to compose more dynamic queries.

For example:

```c
S_SQL_RegisterFormatString("players","table");
S_SQL_RegisterFormatString("id","condition");
S_SQL_RegisterFormatString("1","condition_value");
new query[SQL_QUERY_SIZE];
S_SQL_FormatQueryTo(query,sizeof query,"SELECT * FROM [Table:<table>] [IfStringHasValue:<condition,condition_value>]{WHERE [ConditionFormat:<condition,condition_value>]}");
```
Result:
```sql
SELECT * FROM `players` WHERE `players`.`id`='1'
```

## 🧩 Query Chain Format

### How to use
Prefix: `S_SQL`

Example 1:
```pawn
S_SQL.Table("account").Select("*").Where("id",SQL_EQUAL,"1").Limit(5);
```
Hasil: 
```sql
SELECT * FROM `account` WHERE `account`.`id`='1' LIMIT 5
```

Example 2:
```pawn
S_SQL.Table("account").Update("name","David").Update("level","1").Where("id",SQL_EQUAL,"1").OrWhere("staff",SQL_EQUAL,"1").Limit(1);
```
Hasil: 
```sql
UPDATE `account` SET `account`.`name`='David',`account`.`level`='1' WHERE `account`.`id`='1' OR `account`.`staff`='1' LIMIT 1
```

You can use it without any sequential order

Example:
```pawn
S_SQL.Limit(5).Where("id",SQL_EQUAL,"1").Select("*").Table("account");
```
Hasil: 
```sql
SELECT * FROM `account` WHERE `account`.`id`='1' LIMIT 5
```

---

## ⚠️ Important Notes

- Make sure a MySQL connection is available before running queries.
- Make sure all dependencies are installed.
- Do not use S_SQL before including PawnPlus and a_mysql.
- Pay attention to buffer capacity when creating long queries.
- Use `WHERE` in UPDATE if you only want to change specific data.
- `SQL_Select` does not provide row fetching directly.
- Built-in query functions wait for execution results through PawnPlus's Task mechanism.

---

## 📄 License

S_SQL is licensed under the MIT License.

See [LICENSE](LICENSE) for more information.

## 🤝 Contributing

Bug reports, and suggestions are welcome!

If you find an issue or have an idea to improve `S_SQL`, feel free to open an **issue** or submit a **pull request**.

## 👨‍💻 Author

**syahbiCH**

GitHub: [@syahbiCH](https://github.com/syahbiCH)

Repository: [S_SQL](https://github.com/syahbiCH/S_SQL)

---
