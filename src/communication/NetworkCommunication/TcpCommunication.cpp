#include "TcpCommunication.h"
#include <QMetaObject>
TcpCommunication::TcpCommunication(QObject* parent)
    : AbstractCommunication(parent)
    , m_socket(nullptr)
{
}

TcpCommunication::~TcpCommunication()
{
    disconnect();
}

bool TcpCommunication::_connect()
{
    if (m_connected)
    {
        return true;
    }

    if (!m_socket)
    {
        m_socket = new QTcpSocket(this);

        connect(m_socket, &QTcpSocket::readyRead,
                this, [this]()
        {
            QByteArray data = m_socket->readAll();
            emit dataReceived(data);
            emit bytesReceived(data.size());
        });

        connect(m_socket, &QTcpSocket::connected,
                this, [this]()
        {
            m_connected = true;
            emit connectionStatusChanged(true);
        });

        connect(m_socket, &QTcpSocket::disconnected,
                this, [this]()
        {
            m_connected = false;
            emit connectionStatusChanged(false);
        });

        connect(m_socket, QOverload<QAbstractSocket::SocketError>::of(&QAbstractSocket::errorOccurred),
                this, [this](QAbstractSocket::SocketError error)
        {
            if (error != QAbstractSocket::UnknownSocketError)
            {
                QString msg = QString("TCP error: %1").arg(m_socket->errorString());
                emit errorOccurred(static_cast<int>(error), msg);
            }
        });
    }

    QString host = m_parameters.value("host", "localhost").toString();
    int port = m_parameters.value("port", 8080).toInt();

    m_socket->connectToHost(host, port);

    if (m_parameters.value("waitForConnected", true).toBool())
    {
        int timeout = m_parameters.value("timeout", 5000).toInt();
        if (!m_socket->waitForConnected(timeout))
        {
            emit errorOccurred(static_cast<int>(m_socket->error()),
                               m_socket->errorString());
            return false;
        }
    }

    return true;
}

void TcpCommunication::disconnect()
{
    if (m_socket && m_connected)
    {
        m_socket->disconnectFromHost();
        if (m_socket->state() != QAbstractSocket::UnconnectedState)
        {
            m_socket->waitForDisconnected(1000);
        }
        m_connected = false;
        emit connectionStatusChanged(false);
    }
}

bool TcpCommunication::isConnected() const
{
    return m_connected && m_socket &&
           m_socket->state() == QAbstractSocket::ConnectedState;
}

bool TcpCommunication::send(const QByteArray& data, bool async)
{
    Q_UNUSED(async);

    if (!isConnected())
    {
        return false;
    }

    qint64 bytesWrittenRes = m_socket->write(data);
    if (bytesWrittenRes > 0)
    {
        emit bytesWritten(bytesWrittenRes);
    }

    return bytesWrittenRes > 0;
}

QByteArray TcpCommunication::receive(int timeout)
{
    if (!isConnected())
    {
        return QByteArray();
    }

    if (m_socket->waitForReadyRead(timeout))
    {
        QByteArray data = m_socket->readAll();
        emit bytesReceived(data.size());
        return data;
    }

    return QByteArray();
}

QString TcpCommunication::getConnectionType() const
{
    return "TCP";
}

QString TcpCommunication::getConnectionInfo() const
{
    if (!m_socket)
    {
        return "Not initialized";
    }

    return QString("Host: %1:%2, Connected: %3")
           .arg(m_socket->peerAddress().toString())
           .arg(m_socket->peerPort())
           .arg(m_connected ? "Yes" : "No");
}
