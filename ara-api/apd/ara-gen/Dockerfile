FROM ubuntu:xenial

# Install all native packages that we need; everything else
# is installed into a user venv with pip.
RUN apt-get update && apt-get install -y \
        build-essential \
        locales \
        python3.8 \
        python3-pip \
        python3-venv \
        libxml2-dev \
        libxml2-utils \
        libxslt1-dev \
        zlib1g-dev \
    && rm -rf /var/lib/apt/lists/*

RUN pip3 install pipenv

# The generator requires a UTF-8 locale.
RUN locale-gen en_US.UTF-8
ENV LANG en_US.UTF-8
ENV LANGUAGE en_US:en
ENV LC_ALL en_US.UTF-8

# Let's not build as root.
# The uid 109 is the "well-known" UID from codeci's "jenkins" user.
# "-m" is for creating /home/jenkins, which is used by pipenv for /home/jenkins/.venv
RUN useradd jenkins -m -u 109

# Create directory for a pre-configured Python venv
RUN mkdir /venv && chown jenkins /venv

# Run everything else as jenkins user, so that pip does not complain
# about different permissions for the venv contents.
USER jenkins

#
# Pre-configure a Python venv with all prerequisites, so that our build job
# does not have to do it again and again.
#

# This is the master list of prerequisites with exact version numbers.
COPY Pipfile.lock /home/jenkins/Pipfile.lock
# pipenv seems to require that 'Pipfile' exists, even when --ignore-pipfile is given.
COPY Pipfile /home/jenkins/Pipfile

# Let our venv refer to /venv, so that our current CI job configuration keeps working.
RUN ln -s /venv /home/jenkins/.venv
ENV PIPENV_VENV_IN_PROJECT=1

# Install all prerequisites.
RUN cd /home/jenkins && pipenv install --dev --ignore-pipfile
