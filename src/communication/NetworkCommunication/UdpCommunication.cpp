#include "UdpCommunication.h"
#include <QMetaObject>
UdpCommunication::UdpCommunication(QObject* parent)
    : AbstractCommunication(parent)
    , m_socket(nullptr)
    , m_remotePort(0)
{
}

UdpCommunication::~UdpCommunication()
{
    disconnect();
}

bool UdpCommunication::_connect()
{
    if (m_connected) {
        return true;
    }

    if (!m_socket) {
        m_socket = new QUdpSocket(this);
        
        connect(m_socket, &QUdpSocket::readyRead,
                this, [this]() {
            while (m_socket->hasPendingDatagrams()) {
                QByteArray datagram;
                datagram.resize(m_socket->pendingDatagramSize());
                
                QHostAddress sender;
                quint16 senderPort;
                
                m_socket->readDatagram(datagram.data(), datagram.size(),
                                      &sender, &senderPort);
                                      
                emit dataReceived(datagram);
                emit bytesReceived(datagram.size());
            }
        });
    }

    int bindPort = m_parameters.value("bindPort", 0).toInt();
    
    if (bindPort > 0) {
        QHostAddress bindAddress = m_parameters.value("bindAddress", 
            QHostAddress::Any).value<QHostAddress>();
            
        if (!m_socket->bind(bindAddress, bindPort)) {
            emit errorOccurred(static_cast<int>(m_socket->error()),
                             m_socket->errorString());
            return false;
        }
    }

    QString remoteHost = m_parameters.value("remoteHost").toString();
    m_remotePort = m_parameters.value("remotePort", 0).toInt();
    
    if (!remoteHost.isEmpty() && m_remotePort > 0) {
        m_remoteHost.setAddress(remoteHost);
    }

    m_connected = true;
    emit connectionStatusChanged(true);
    return true;
}

void UdpCommunication::disconnect()
{
    if (m_socket && m_connected) {
        m_socket->close();
        m_connected = false;
        emit connectionStatusChanged(false);
    }
}

bool UdpCommunication::isConnected() const
{
    return m_connected && m_socket && m_socket->isOpen();
}

bool UdpCommunication::send(const QByteArray& data, bool async)
{
    Q_UNUSED(async);
    
    if (!isConnected()) {
        return false;
    }

    qint64 bytesSent = 0;
    
    if (!m_remoteHost.isNull() && m_remotePort > 0) {
        bytesSent = m_socket->writeDatagram(data, m_remoteHost, m_remotePort);
    } else {
        bytesSent = m_socket->writeDatagram(data, data.size(), 
                                           QHostAddress::Broadcast, 
                                           m_remotePort);
    }
    
    if (bytesSent > 0) {
        emit bytesWritten(bytesSent);
    }
    
    return bytesSent > 0;
}

QByteArray UdpCommunication::receive(int timeout)
{
    if (!isConnected()) {
        return QByteArray();
    }

    if (m_socket->waitForReadyRead(timeout)) {
        QByteArray datagram;
        datagram.resize(m_socket->pendingDatagramSize());
        
        QHostAddress sender;
        quint16 senderPort;
        
        m_socket->readDatagram(datagram.data(), datagram.size(),
                              &sender, &senderPort);
                              
        emit bytesReceived(datagram.size());
        return datagram;
    }
    
    return QByteArray();
}

QString UdpCommunication::getConnectionType() const
{
    return "UDP";
}

QString UdpCommunication::getConnectionInfo() const
{
    if (!m_socket) {
        return "Not initialized";
    }
    
    return QString("Bound: %1:%2, Remote: %3:%4")
        .arg(m_socket->localAddress().toString())
        .arg(m_socket->localPort())
        .arg(m_remoteHost.toString())
        .arg(m_remotePort);
}
