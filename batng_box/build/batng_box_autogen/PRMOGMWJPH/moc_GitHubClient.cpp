/****************************************************************************
** Meta object code from reading C++ file 'GitHubClient.h'
**
** Created by: The Qt Meta Object Compiler version 68 (Qt 6.4.2)
**
** WARNING! All changes made in this file will be lost!
*****************************************************************************/

#include <memory>
#include "../../../src/core/GitHubClient.h"
#include <QtCore/qmetatype.h>
#if !defined(Q_MOC_OUTPUT_REVISION)
#error "The header file 'GitHubClient.h' doesn't include <QObject>."
#elif Q_MOC_OUTPUT_REVISION != 68
#error "This file was generated using the moc from 6.4.2. It"
#error "cannot be used with the include files from this version of Qt."
#error "(The moc has changed too much.)"
#endif

#ifndef Q_CONSTINIT
#define Q_CONSTINIT
#endif

QT_BEGIN_MOC_NAMESPACE
QT_WARNING_PUSH
QT_WARNING_DISABLE_DEPRECATED
namespace {
struct qt_meta_stringdata_GitHubClient_t {
    uint offsetsAndSizes[52];
    char stringdata0[13];
    char stringdata1[9];
    char stringdata2[1];
    char stringdata3[6];
    char stringdata4[12];
    char stringdata5[12];
    char stringdata6[13];
    char stringdata7[12];
    char stringdata8[6];
    char stringdata9[15];
    char stringdata10[5];
    char stringdata11[9];
    char stringdata12[13];
    char stringdata13[7];
    char stringdata14[12];
    char stringdata15[6];
    char stringdata16[14];
    char stringdata17[8];
    char stringdata18[13];
    char stringdata19[7];
    char stringdata20[8];
    char stringdata21[12];
    char stringdata22[9];
    char stringdata23[14];
    char stringdata24[8];
    char stringdata25[8];
};
#define QT_MOC_LITERAL(ofs, len) \
    uint(sizeof(qt_meta_stringdata_GitHubClient_t::offsetsAndSizes) + ofs), len 
Q_CONSTINIT static const qt_meta_stringdata_GitHubClient_t qt_meta_stringdata_GitHubClient = {
    {
        QT_MOC_LITERAL(0, 12),  // "GitHubClient"
        QT_MOC_LITERAL(13, 8),  // "verified"
        QT_MOC_LITERAL(22, 0),  // ""
        QT_MOC_LITERAL(23, 5),  // "login"
        QT_MOC_LITERAL(29, 11),  // "displayName"
        QT_MOC_LITERAL(41, 11),  // "publicRepos"
        QT_MOC_LITERAL(53, 12),  // "privateRepos"
        QT_MOC_LITERAL(66, 11),  // "reposLoaded"
        QT_MOC_LITERAL(78, 5),  // "repos"
        QT_MOC_LITERAL(84, 14),  // "branchesLoaded"
        QT_MOC_LITERAL(99, 4),  // "repo"
        QT_MOC_LITERAL(104, 8),  // "branches"
        QT_MOC_LITERAL(113, 12),  // "issuesLoaded"
        QT_MOC_LITERAL(126, 6),  // "issues"
        QT_MOC_LITERAL(133, 11),  // "pullsLoaded"
        QT_MOC_LITERAL(145, 5),  // "pulls"
        QT_MOC_LITERAL(151, 13),  // "commitsLoaded"
        QT_MOC_LITERAL(165, 7),  // "commits"
        QT_MOC_LITERAL(173, 12),  // "issueCreated"
        QT_MOC_LITERAL(186, 6),  // "number"
        QT_MOC_LITERAL(193, 7),  // "htmlUrl"
        QT_MOC_LITERAL(201, 11),  // "repoCreated"
        QT_MOC_LITERAL(213, 8),  // "fullName"
        QT_MOC_LITERAL(222, 13),  // "requestFailed"
        QT_MOC_LITERAL(236, 7),  // "context"
        QT_MOC_LITERAL(244, 7)   // "message"
    },
    "GitHubClient",
    "verified",
    "",
    "login",
    "displayName",
    "publicRepos",
    "privateRepos",
    "reposLoaded",
    "repos",
    "branchesLoaded",
    "repo",
    "branches",
    "issuesLoaded",
    "issues",
    "pullsLoaded",
    "pulls",
    "commitsLoaded",
    "commits",
    "issueCreated",
    "number",
    "htmlUrl",
    "repoCreated",
    "fullName",
    "requestFailed",
    "context",
    "message"
};
#undef QT_MOC_LITERAL
} // unnamed namespace

Q_CONSTINIT static const uint qt_meta_data_GitHubClient[] = {

 // content:
      10,       // revision
       0,       // classname
       0,    0, // classinfo
       9,   14, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       9,       // signalCount

 // signals: name, argc, parameters, tag, flags, initial metatype offsets
       1,    4,   68,    2, 0x06,    1 /* Public */,
       7,    1,   77,    2, 0x06,    6 /* Public */,
       9,    2,   80,    2, 0x06,    8 /* Public */,
      12,    2,   85,    2, 0x06,   11 /* Public */,
      14,    2,   90,    2, 0x06,   14 /* Public */,
      16,    2,   95,    2, 0x06,   17 /* Public */,
      18,    3,  100,    2, 0x06,   20 /* Public */,
      21,    2,  107,    2, 0x06,   24 /* Public */,
      23,    2,  112,    2, 0x06,   27 /* Public */,

 // signals: parameters
    QMetaType::Void, QMetaType::QString, QMetaType::QString, QMetaType::Int, QMetaType::Int,    3,    4,    5,    6,
    QMetaType::Void, QMetaType::QJsonArray,    8,
    QMetaType::Void, QMetaType::QString, QMetaType::QJsonArray,   10,   11,
    QMetaType::Void, QMetaType::QString, QMetaType::QJsonArray,   10,   13,
    QMetaType::Void, QMetaType::QString, QMetaType::QJsonArray,   10,   15,
    QMetaType::Void, QMetaType::QString, QMetaType::QJsonArray,   10,   17,
    QMetaType::Void, QMetaType::QString, QMetaType::Int, QMetaType::QString,   10,   19,   20,
    QMetaType::Void, QMetaType::QString, QMetaType::QString,   22,   20,
    QMetaType::Void, QMetaType::QString, QMetaType::QString,   24,   25,

       0        // eod
};

Q_CONSTINIT const QMetaObject GitHubClient::staticMetaObject = { {
    QMetaObject::SuperData::link<QObject::staticMetaObject>(),
    qt_meta_stringdata_GitHubClient.offsetsAndSizes,
    qt_meta_data_GitHubClient,
    qt_static_metacall,
    nullptr,
    qt_incomplete_metaTypeArray<qt_meta_stringdata_GitHubClient_t,
        // Q_OBJECT / Q_GADGET
        QtPrivate::TypeAndForceComplete<GitHubClient, std::true_type>,
        // method 'verified'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        QtPrivate::TypeAndForceComplete<const QString &, std::false_type>,
        QtPrivate::TypeAndForceComplete<const QString &, std::false_type>,
        QtPrivate::TypeAndForceComplete<int, std::false_type>,
        QtPrivate::TypeAndForceComplete<int, std::false_type>,
        // method 'reposLoaded'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        QtPrivate::TypeAndForceComplete<const QJsonArray &, std::false_type>,
        // method 'branchesLoaded'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        QtPrivate::TypeAndForceComplete<const QString &, std::false_type>,
        QtPrivate::TypeAndForceComplete<const QJsonArray &, std::false_type>,
        // method 'issuesLoaded'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        QtPrivate::TypeAndForceComplete<const QString &, std::false_type>,
        QtPrivate::TypeAndForceComplete<const QJsonArray &, std::false_type>,
        // method 'pullsLoaded'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        QtPrivate::TypeAndForceComplete<const QString &, std::false_type>,
        QtPrivate::TypeAndForceComplete<const QJsonArray &, std::false_type>,
        // method 'commitsLoaded'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        QtPrivate::TypeAndForceComplete<const QString &, std::false_type>,
        QtPrivate::TypeAndForceComplete<const QJsonArray &, std::false_type>,
        // method 'issueCreated'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        QtPrivate::TypeAndForceComplete<const QString &, std::false_type>,
        QtPrivate::TypeAndForceComplete<int, std::false_type>,
        QtPrivate::TypeAndForceComplete<const QString &, std::false_type>,
        // method 'repoCreated'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        QtPrivate::TypeAndForceComplete<const QString &, std::false_type>,
        QtPrivate::TypeAndForceComplete<const QString &, std::false_type>,
        // method 'requestFailed'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        QtPrivate::TypeAndForceComplete<const QString &, std::false_type>,
        QtPrivate::TypeAndForceComplete<const QString &, std::false_type>
    >,
    nullptr
} };

void GitHubClient::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        auto *_t = static_cast<GitHubClient *>(_o);
        (void)_t;
        switch (_id) {
        case 0: _t->verified((*reinterpret_cast< std::add_pointer_t<QString>>(_a[1])),(*reinterpret_cast< std::add_pointer_t<QString>>(_a[2])),(*reinterpret_cast< std::add_pointer_t<int>>(_a[3])),(*reinterpret_cast< std::add_pointer_t<int>>(_a[4]))); break;
        case 1: _t->reposLoaded((*reinterpret_cast< std::add_pointer_t<QJsonArray>>(_a[1]))); break;
        case 2: _t->branchesLoaded((*reinterpret_cast< std::add_pointer_t<QString>>(_a[1])),(*reinterpret_cast< std::add_pointer_t<QJsonArray>>(_a[2]))); break;
        case 3: _t->issuesLoaded((*reinterpret_cast< std::add_pointer_t<QString>>(_a[1])),(*reinterpret_cast< std::add_pointer_t<QJsonArray>>(_a[2]))); break;
        case 4: _t->pullsLoaded((*reinterpret_cast< std::add_pointer_t<QString>>(_a[1])),(*reinterpret_cast< std::add_pointer_t<QJsonArray>>(_a[2]))); break;
        case 5: _t->commitsLoaded((*reinterpret_cast< std::add_pointer_t<QString>>(_a[1])),(*reinterpret_cast< std::add_pointer_t<QJsonArray>>(_a[2]))); break;
        case 6: _t->issueCreated((*reinterpret_cast< std::add_pointer_t<QString>>(_a[1])),(*reinterpret_cast< std::add_pointer_t<int>>(_a[2])),(*reinterpret_cast< std::add_pointer_t<QString>>(_a[3]))); break;
        case 7: _t->repoCreated((*reinterpret_cast< std::add_pointer_t<QString>>(_a[1])),(*reinterpret_cast< std::add_pointer_t<QString>>(_a[2]))); break;
        case 8: _t->requestFailed((*reinterpret_cast< std::add_pointer_t<QString>>(_a[1])),(*reinterpret_cast< std::add_pointer_t<QString>>(_a[2]))); break;
        default: ;
        }
    } else if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        {
            using _t = void (GitHubClient::*)(const QString & , const QString & , int , int );
            if (_t _q_method = &GitHubClient::verified; *reinterpret_cast<_t *>(_a[1]) == _q_method) {
                *result = 0;
                return;
            }
        }
        {
            using _t = void (GitHubClient::*)(const QJsonArray & );
            if (_t _q_method = &GitHubClient::reposLoaded; *reinterpret_cast<_t *>(_a[1]) == _q_method) {
                *result = 1;
                return;
            }
        }
        {
            using _t = void (GitHubClient::*)(const QString & , const QJsonArray & );
            if (_t _q_method = &GitHubClient::branchesLoaded; *reinterpret_cast<_t *>(_a[1]) == _q_method) {
                *result = 2;
                return;
            }
        }
        {
            using _t = void (GitHubClient::*)(const QString & , const QJsonArray & );
            if (_t _q_method = &GitHubClient::issuesLoaded; *reinterpret_cast<_t *>(_a[1]) == _q_method) {
                *result = 3;
                return;
            }
        }
        {
            using _t = void (GitHubClient::*)(const QString & , const QJsonArray & );
            if (_t _q_method = &GitHubClient::pullsLoaded; *reinterpret_cast<_t *>(_a[1]) == _q_method) {
                *result = 4;
                return;
            }
        }
        {
            using _t = void (GitHubClient::*)(const QString & , const QJsonArray & );
            if (_t _q_method = &GitHubClient::commitsLoaded; *reinterpret_cast<_t *>(_a[1]) == _q_method) {
                *result = 5;
                return;
            }
        }
        {
            using _t = void (GitHubClient::*)(const QString & , int , const QString & );
            if (_t _q_method = &GitHubClient::issueCreated; *reinterpret_cast<_t *>(_a[1]) == _q_method) {
                *result = 6;
                return;
            }
        }
        {
            using _t = void (GitHubClient::*)(const QString & , const QString & );
            if (_t _q_method = &GitHubClient::repoCreated; *reinterpret_cast<_t *>(_a[1]) == _q_method) {
                *result = 7;
                return;
            }
        }
        {
            using _t = void (GitHubClient::*)(const QString & , const QString & );
            if (_t _q_method = &GitHubClient::requestFailed; *reinterpret_cast<_t *>(_a[1]) == _q_method) {
                *result = 8;
                return;
            }
        }
    }
}

const QMetaObject *GitHubClient::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *GitHubClient::qt_metacast(const char *_clname)
{
    if (!_clname) return nullptr;
    if (!strcmp(_clname, qt_meta_stringdata_GitHubClient.stringdata0))
        return static_cast<void*>(this);
    return QObject::qt_metacast(_clname);
}

int GitHubClient::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QObject::qt_metacall(_c, _id, _a);
    if (_id < 0)
        return _id;
    if (_c == QMetaObject::InvokeMetaMethod) {
        if (_id < 9)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 9;
    } else if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        if (_id < 9)
            *reinterpret_cast<QMetaType *>(_a[0]) = QMetaType();
        _id -= 9;
    }
    return _id;
}

// SIGNAL 0
void GitHubClient::verified(const QString & _t1, const QString & _t2, int _t3, int _t4)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t2))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t3))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t4))) };
    QMetaObject::activate(this, &staticMetaObject, 0, _a);
}

// SIGNAL 1
void GitHubClient::reposLoaded(const QJsonArray & _t1)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))) };
    QMetaObject::activate(this, &staticMetaObject, 1, _a);
}

// SIGNAL 2
void GitHubClient::branchesLoaded(const QString & _t1, const QJsonArray & _t2)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t2))) };
    QMetaObject::activate(this, &staticMetaObject, 2, _a);
}

// SIGNAL 3
void GitHubClient::issuesLoaded(const QString & _t1, const QJsonArray & _t2)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t2))) };
    QMetaObject::activate(this, &staticMetaObject, 3, _a);
}

// SIGNAL 4
void GitHubClient::pullsLoaded(const QString & _t1, const QJsonArray & _t2)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t2))) };
    QMetaObject::activate(this, &staticMetaObject, 4, _a);
}

// SIGNAL 5
void GitHubClient::commitsLoaded(const QString & _t1, const QJsonArray & _t2)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t2))) };
    QMetaObject::activate(this, &staticMetaObject, 5, _a);
}

// SIGNAL 6
void GitHubClient::issueCreated(const QString & _t1, int _t2, const QString & _t3)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t2))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t3))) };
    QMetaObject::activate(this, &staticMetaObject, 6, _a);
}

// SIGNAL 7
void GitHubClient::repoCreated(const QString & _t1, const QString & _t2)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t2))) };
    QMetaObject::activate(this, &staticMetaObject, 7, _a);
}

// SIGNAL 8
void GitHubClient::requestFailed(const QString & _t1, const QString & _t2)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))), const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t2))) };
    QMetaObject::activate(this, &staticMetaObject, 8, _a);
}
QT_WARNING_POP
QT_END_MOC_NAMESPACE
