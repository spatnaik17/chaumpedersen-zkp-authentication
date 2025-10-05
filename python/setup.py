from setuptools import setup, find_packages

setup(
    name='zkp-auth-python',
    version='1.0.0',
    description='Zero-Knowledge Proof Authentication System (Python)',
    author='ZKP Team',
    packages=find_packages(),
    python_requires='>=3.8',
    install_requires=[
        'flask>=2.3.0',
        'requests>=2.31.0',
        'sympy>=1.12',
    ],
    extras_require={
        'test': ['pytest>=7.4.0'],
    },
    entry_points={
        'console_scripts': [
            'zkp-server=server.main:main',
            'zkp-client=client.cli_client:main',
        ],
    },
)
