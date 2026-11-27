from setuptools import find_packages, setup

package_name = 'fake_tcp_device'

setup(
    name=package_name,
    version='0.1.0',
    packages=find_packages(exclude=['test']),
    data_files=[
        ('share/ament_index/resource_index/packages', ['resource/' + package_name]),
        ('share/' + package_name, ['package.xml']),
    ],
    install_requires=['setuptools'],
    zip_safe=True,
    maintainer='sou4862ii-art',
    maintainer_email='285367716+sou4862ii-art@users.noreply.github.com',
    description='疑似計測装置：温度の値を TCP で送り続けるサーバー',
    license='MIT',
    extras_require={'test': ['pytest']},
    entry_points={
        'console_scripts': [
            'fake_device = fake_tcp_device.device:main',
        ],
    },
)
