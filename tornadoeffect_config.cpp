#include <KCModule>
#include <KConfigGroup>
#include <KPluginFactory>
#include <KSharedConfig>
#include <QDBusConnection>
#include <QDBusMessage>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QSpinBox>

class TornadoEffectConfig : public KCModule
{
    Q_OBJECT
public:
    explicit TornadoEffectConfig(QObject *parent, const KPluginMetaData &data)
        : KCModule(parent, data)
    {
        auto *layout = new QFormLayout(widget());

        m_duration = new QSpinBox(widget());
        m_duration->setRange(100, 3000);
        m_duration->setSingleStep(20);
        m_duration->setSuffix(QStringLiteral(" ms"));
        layout->addRow(QStringLiteral("Διάρκεια (Duration):"), m_duration);

        m_rotations = new QDoubleSpinBox(widget());
        m_rotations->setRange(0.5, 10.0);
        m_rotations->setSingleStep(0.25);
        m_rotations->setDecimals(2);
        layout->addRow(QStringLiteral("Περιστροφές (Rotations):"), m_rotations);

        m_swirl = new QDoubleSpinBox(widget());
        m_swirl->setRange(0.0, 300.0);
        m_swirl->setSingleStep(5.0);
        m_swirl->setSuffix(QStringLiteral(" px"));
        layout->addRow(QStringLiteral("Εύρος δίνης (Swirl Amplitude):"), m_swirl);

        connect(m_duration, &QSpinBox::valueChanged, this, &TornadoEffectConfig::markAsChanged);
        connect(m_rotations, &QDoubleSpinBox::valueChanged, this, &TornadoEffectConfig::markAsChanged);
        connect(m_swirl, &QDoubleSpinBox::valueChanged, this, &TornadoEffectConfig::markAsChanged);
    }

    void load() override
    {
        KConfigGroup conf = KSharedConfig::openConfig(QStringLiteral("kwinrc"))
                                ->group(QStringLiteral("Effect-kwin6_effect_tornado_minimize"));
        m_duration->setValue(conf.readEntry(QStringLiteral("Duration"), 480));
        m_rotations->setValue(conf.readEntry(QStringLiteral("Rotations"), 2.75));
        m_swirl->setValue(conf.readEntry(QStringLiteral("SwirlAmplitude"), 75.0));
        setNeedsSave(false);
    }

    void save() override
    {
        KConfigGroup conf = KSharedConfig::openConfig(QStringLiteral("kwinrc"))
                                ->group(QStringLiteral("Effect-kwin6_effect_tornado_minimize"));
        conf.writeEntry(QStringLiteral("Duration"), m_duration->value());
        conf.writeEntry(QStringLiteral("Rotations"), m_rotations->value());
        conf.writeEntry(QStringLiteral("SwirlAmplitude"), m_swirl->value());
        conf.sync();

        QDBusMessage msg = QDBusMessage::createMethodCall(
            QStringLiteral("org.kde.KWin"),
            QStringLiteral("/KWin"),
            QStringLiteral("org.kde.KWin"),
            QStringLiteral("reconfigure"));
        QDBusConnection::sessionBus().send(msg);
        setNeedsSave(false);
    }

    void defaults() override
    {
        m_duration->setValue(480);
        m_rotations->setValue(2.75);
        m_swirl->setValue(75.0);
        markAsChanged();
    }

private:
    QSpinBox *m_duration = nullptr;
    QDoubleSpinBox *m_rotations = nullptr;
    QDoubleSpinBox *m_swirl = nullptr;
};

K_PLUGIN_CLASS_WITH_JSON(TornadoEffectConfig, "metadata.json")

#include "tornadoeffect_config.moc"
